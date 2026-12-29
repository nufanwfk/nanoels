#pragma once
#include "command_slot.h"
// The application side of one axis. Included after H5's ::Axis is complete, used
// from loop() with the axis mutex held.
namespace motion {
static_assert(sizeof(long)==sizeof(int32_t),"H5 axis coordinates are signed 32-bit");
inline AxisSnapshot snapshotLocked(const ::Axis& axis){
 return {{int32_t(axis.pos),int32_t(axis.motorPos),int32_t(axis.posGlobal)},uint32_t(axis.backlashSteps)};
}
inline bool sameCoordinates(const ::Axis& axis,const Position& p){
 return axis.pos==p.tool&&axis.motorPos==p.motor&&axis.posGlobal==p.global;
}

// Application owns H5 bookkeeping. Worker owns raw authorization and
// confirmed count. Reconcile one coherent pair under existing mutex;
// never wait for that mutex inside refill.
struct H5Ledger {
 SignedMove move{};
 uint32_t accounted=0;
 bool claimed=false;

 bool claimLocked(::Axis& axis,const SignedMove& command){
   if(claimed||!command.valid||axis.pendingPos!=0||!axis.active||
      !sameCoordinates(axis,command.initial.pos)||
      axis.backlashSteps<0||uint32_t(axis.backlashSteps)!=command.initial.backlash)
     return false;
   move=command;accounted=0;claimed=true;
   // Must already own exclusive STEP before publishing pendingPos.
   axis.pendingPos=int32_t(int64_t(move.direction)*move.target);
   axis.continuous=false;return true;
 }
 bool matchesLocked(const ::Axis& axis)const{
   // pendingPos only shows what is left. Setting it to 0, as stock does to drop a move, isn't a lost
   // position. The one who does it also has to cancel the move.
   Position previous{};int32_t previousPending=0;
   return claimed&&move.reconcile(move.target,accounted,previous,previousPending)&&
     sameCoordinates(axis,previous)&&
     axis.backlashSteps>=0&&uint32_t(axis.backlashSteps)==move.initial.backlash;
 }
 bool updateLocked(::Axis& axis,uint32_t authorized,uint32_t actual,
                   uint32_t observationUs){
   if(!matchesLocked(axis)||actual<accounted)return false;
   Position p{};int32_t pending=0;
   if(!move.reconcile(authorized,actual,p,pending))return false;
   axis.pos=p.tool;axis.motorPos=p.motor;axis.posGlobal=p.global;axis.pendingPos=pending;
   if(actual!=accounted){
     axis.stepStartUs=observationUs;accounted=actual;
   }
   return true;
 }
 // The same steps so far, with another end.
 bool reviseLocked(::Axis& axis,const SignedMove& next){
   if(!matchesLocked(axis)||!next.valid||next.direction!=move.direction||next.target<accounted)return false;
   move=next;axis.pendingPos=int32_t(int64_t(move.direction)*(move.target-accounted));
   return matchesLocked(axis);
 }
 // The positions are counted from somewhere else now, also those of the axis. The steps stay.
 void shift(int32_t by){
   move.initial.pos.tool-=by;move.initial.pos.motor-=by;move.toolGoal-=by;
 }
 // Only after worker verified true RMT terminal, output idle and exact
 // authorized/emitted reconciliation. Physical position is not implied.
 // Cancelled move can retire short; never auto-resume a cut.
 bool retireLocked(::Axis& axis,uint32_t authorized,uint32_t terminalCount,
                   uint32_t actual,bool outputIdle,bool settled,bool cancelled){
   if(!settled||!matchesLocked(axis)||actual<accounted)return false;
   Position p{};
   if(!move.terminal(authorized,terminalCount,actual,outputIdle,cancelled,p))return false;
   axis.pos=p.tool;axis.motorPos=p.motor;axis.posGlobal=p.global;
   accounted=actual;axis.pendingPos=0;axis.continuous=false;
   claimed=false;return true;
 }
};
// Claims an axis, publishes one move, mirrors its exact progress into H5 and takes
// the axis back after a verified finish.
struct AxisOwner {
 H5Ledger ledger{};
 CommandSlot& slot;
 bool published=false,follows=false; // whether the move follows the spindle
 CommandSlot::Progress last{}; // latest report
 int32_t toolStart=0; // See Move. At rest: where the tool is now.
 explicit AxisOwner(CommandSlot& s):slot(s){}

 // What to add to a tool position to get the one that the hardware goes by.
 int32_t offsetLocked(const ::Axis& a)const{return toolStart-(published?ledger.move.initial.pos.tool:int32_t(a.pos));}
 bool admitLocked(::Axis& a,Move& move,uint32_t nowUs){
   move.toolStart=toolStart;
   if(published||!move.valid()||!ledger.claimLocked(a,move.motor))return false;
   if(!slot.publish(move,nowUs)){
     // No publication, therefore no possibility of a worker pulse.
     a.pendingPos=0;ledger.claimed=false;return false;
   }
   last={};taken=refused=false;published=true;follows=move.follow;return true;
 }
 // A move the worker never started on.
 bool recallLocked(::Axis& a){
   if(!published||!slot.recall())return false;
   a.pendingPos=0;ledger.claimed=false;published=false;return true;
 }
 bool active()const{return published;}
 SignedMove next{}; // The move that was sent as a change.
 bool reviseLocked(Move& move){
   move.toolStart=toolStart;
   if(!published||!slot.revise(move))return false;
   next=move.motor;return true;
 }
 // After reading the progress, which can be from after the change.
 bool settleRevisionLocked(::Axis& a){
   const uint32_t r=slot.revision.load(std::memory_order_acquire);
   if(r!=CommandSlot::Taken&&r!=CommandSlot::Refused)return true;
   const bool good=r==CommandSlot::Refused||ledger.reviseLocked(a,next);
   taken=r==CommandSlot::Taken;refused=!taken;
   slot.revision.store(CommandSlot::NoRevision,std::memory_order_release);
   return good;
 }
 bool taken=false,refused=false; // the last change, until the application has seen it
 void shift(int32_t by){
   ledger.shift(by);
   next.initial.pos.tool-=by;next.initial.pos.motor-=by;next.toolGoal-=by;
 }
 // False if the position can't be trusted any more.
 bool pollLocked(::Axis& a,uint32_t nowUs){
   if(!published)return true;
   const uint32_t s=slot.state.load(std::memory_order_acquire);
   if(s==CommandSlot::Faulted||!ledger.matchesLocked(a)){slot.withdraw();return false;}
   CommandSlot::Progress p{};
   if(s==CommandSlot::Finished){
     if(!slot.snapshot(p)||!settleRevisionLocked(a)||
        !ledger.retireLocked(a,p.authorized,p.terminal,p.actual,p.idle,p.settled,p.cancelled)||
        !slot.acknowledge()){slot.withdraw();return false;}
     toolStart+=int32_t(a.pos)-ledger.move.initial.pos.tool;
     last=p;published=false;return true;
   }
   if(slot.snapshot(p)){
     if(!settleRevisionLocked(a)||!ledger.updateLocked(a,p.authorized,p.actual,p.observedUs)){slot.withdraw();return false;}
     last=p;
   }
   slot.refresh(nowUs);return true;
 }
};
} // namespace motion
