#pragma once
#include <stdint.h>
#include <limits.h>
#include <cmath>
#include <algorithm>

// What a planner hands to the motion controller, and the exact step bookkeeping
// for it. Nothing here knows about threads, starts, hands or lead-in.
namespace motion {

struct Position {
 int32_t tool=0,motor=0,global=0;
};
struct AxisSnapshot {
 Position pos;
 uint32_t backlash=0;
};

// Mirrors stock moveAxis's signed motor/tool relationship, including
// lost travel at reversal. Snapshot only when the old emitter is idle.
// Requested tool endpoint and actual independent PCNT count are distinct.
struct SignedMove {
 AxisSnapshot initial;
 int direction=0;
 uint32_t target=0;
 int32_t toolGoal=0;
 bool valid=false;

 static bool i32(int64_t x){return x>=INT32_MIN&&x<=INT32_MAX;}
 bool snapshotValid() const {
   const auto& a=initial;
   return int64_t(a.pos.motor)>=int64_t(a.pos.tool)-a.backlash&&a.pos.motor<=a.pos.tool;
 }
 // This also models the motor-only backlash take-up command: toolGoal
 // may equal current tool position, with explicit desired DIR.
 static SignedMove build(AxisSnapshot a,int32_t goal,int dir) {
   SignedMove m{a,dir,0,goal,false};
   if((dir!=1&&dir!=-1)||!m.snapshotValid())return m;
   if((int64_t(goal)-a.pos.tool)*dir<0)return m;
   const int64_t motorGoal=int64_t(goal)-(dir<0?int64_t(a.backlash):0);
   const int64_t distance=(motorGoal-a.pos.motor)*dir;
   const int64_t globalGoal=int64_t(a.pos.global)+distance*dir;
   // H5 pendingPos is signed 32-bit. Reject invalid coordinates before
   // authorizing pulses, including overflow in global motor accounting.
   if(distance<0||distance>INT32_MAX||!i32(motorGoal)||!i32(globalGoal))return m;
   m.target=uint32_t(distance);m.valid=true;return m;
 }
 // Reconstruct stock coordinates solely from actual measured pulse count.
 // The caller must obtain acceptedAuthorized from the executor, not
 // derive it from the requested target or elapsed duration.
 bool reconcile(uint32_t acceptedAuthorized,uint32_t actual,Position& out,
                int32_t& pending) const {
   if(!valid||!snapshotValid()||actual>acceptedAuthorized||acceptedAuthorized>target)return false;
   const int64_t motor=int64_t(initial.pos.motor)+int64_t(direction)*actual;
   const int64_t global=int64_t(initial.pos.global)+int64_t(direction)*actual;
   const int64_t tool=direction>0?std::max(int64_t(initial.pos.tool),motor):
     std::min(int64_t(initial.pos.tool),motor+initial.backlash);
   if(!i32(motor)||!i32(global)||!i32(tool)||
      (direction>0?tool>toolGoal:tool<toolGoal))return false;
   if(actual==target&&tool!=toolGoal)return false;
   out={int32_t(tool),int32_t(motor),int32_t(global)};
   pending=int32_t(int64_t(direction)*(target-actual));
   return true;
 }
 // Terminal/quiet verification occurs in the executor before hand-back;
 // reaching the requested position alone is never terminal proof.
 bool terminal(uint32_t authorized,uint32_t terminalCount,uint32_t actual,
               bool outputIdle,bool cancelled,Position& out) const {
   int32_t pending=0;
   if(!outputIdle||actual!=terminalCount||actual!=authorized||
      (!cancelled&&actual!=target))return false;
   return reconcile(authorized,actual,out,pending);
 }
};

// One finite move. Either follow something along a straight line, or go to a position. That can be the
// spindle, the tool of the other axis, or a position that loop() moves. The planner chooses the line, the end and the spindle angle to start
// at; the controller gets onto the line, stays there and slows for the end.
struct Move {
 SignedMove motor;
 bool follow=false;
 // Start when the spindle next passes this angle, in encoder counts. At that
 // pass the axis belongs `lineTravel` steps along this move, negative if that
 // point is behind the starting position. A missed pass means the next one, unless the
 // spindle is so slow that the axis can catch up at its start speed.
 uint32_t launchAngle=0,countsPerTurn=0;
 int32_t launchAfter=0; // The spindle count when it was asked for.
 double lineTravel=0,stepsPerCount=0;
 // One way of a path that goes back and forth with the spindle. The line then goes through
 // `lineTravel` at the spindle position `lineCount`, without waiting for an angle, and
 // stepsPerCount is negative on the way back. The first `takeUp` steps don't move the tool.
 bool resume=false;
 double lineCount=0;
 uint32_t takeUp=0;
 // What it follows. The steps of the other axis, or the position from loop(), take the place of the
 // encoder counts.
 enum Source:uint8_t{Spindle,OtherAxis,Guide} source=Spindle;
 uint8_t lead=0; // Which axis that is.
 // Where the tool of this axis is at the start, in steps that only the hardware made, since power on. The
 // other axis goes by that, so a new zero makes no difference to it.
 int32_t toolStart=0;
 uint32_t jitter=0; // Counts that the encoder may turn back without the axis.
 uint32_t startRate=0,maxRate=0,acceleration=0,deceleration=0;
 // Slowing down for the end may be harder, 0 for the same. With `deadStop` it keeps
 // its speed up to the last step.
 static constexpr uint32_t deadStop=UINT32_MAX;
 uint32_t endDeceleration=0;
 // A jog has to end where it was asked to, even if that came too late to slow down fully.
 bool abruptEnd=false;
 bool valid()const{
   if(!motor.valid||!motor.target||!motor.snapshotValid()||!startRate||startRate>maxRate||
      !acceleration||!deceleration)return false;
   if(!follow)return true;
   if(!std::isfinite(stepsPerCount)||stepsPerCount==0||!std::isfinite(lineTravel))return false;
   if(int64_t(takeUp)!=int64_t(motor.target)-(int64_t(motor.toolGoal)-motor.initial.pos.tool)*motor.direction)return false;
   if(source!=Spindle&&!resume)return false;
   if(resume)return std::isfinite(lineCount)&&takeUp<motor.target;
   return countsPerTurn&&launchAngle<countsPerTurn&&stepsPerCount>0;
 }
};
} // namespace motion
