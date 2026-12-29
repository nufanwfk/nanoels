#pragma once
#include "command.h"
#include <atomic>

namespace motion {
// A position that loop() moves, for an axis to follow. One writer and one reader, which never waits. The
// reader has the higher priority on the same core.
struct Guide {
 struct Sample{double pos;float speed,accel;uint32_t us;};
 void write(double pos,float speed,float accel,uint32_t us){
   const uint32_t s=seq.load(std::memory_order_relaxed);
   seq.store(s+1,std::memory_order_relaxed);
   std::atomic_thread_fence(std::memory_order_seq_cst);
   sample.pos=pos;sample.speed=speed;sample.accel=accel;sample.us=us;
   std::atomic_thread_fence(std::memory_order_seq_cst);
   seq.store(s+2,std::memory_order_release);
 }
 __attribute__((always_inline)) bool read(Sample& out)const{
   const uint32_t s=seq.load(std::memory_order_acquire);
   if(!s||(s&1U))return false;
   out.pos=sample.pos;out.speed=sample.speed;out.accel=sample.accel;out.us=sample.us;
   std::atomic_thread_fence(std::memory_order_acquire);
   return s==seq.load(std::memory_order_acquire);
 }
private:
 std::atomic<uint32_t> seq{0};
 volatile Sample sample{};
};
// Single application producer, single motion-task consumer. One
// immutable handoff per axis (not a queue or new planner). The high
// priority task cannot wait on the H5 axis or motion mutex. A separate
// sticky STOP and the already approved supervisor lease constrain every
// renewal and start. No other task may mutate an in-flight command.
struct CommandSlot {
 enum State:uint32_t { Empty, Published, Owned, Finished, Faulted };
 struct Progress {
   uint32_t authorized,actual,rate,observedUs,terminal;
   bool idle,settled,cancelled;
   int32_t lineErrorMilli=0;uint32_t feed=0;bool following=false;
   // Where the spindle was at the start of the line, once it has started, and whether the move
   // ended because the spindle went back.
   bool launched=false,turned=false;int32_t launchCount=0;
 };
 static constexpr uint32_t leaseUs=4500;
 std::atomic<uint32_t> state{Empty},heartbeatUs{0},stopRequested{0},brakeBoundary{0};
 Move command{};
 // A change to the move that is running, from the application. The worker takes it at its next
 // wake, for the steps that it hasn't granted yet, or refuses it.
 enum Revision:uint32_t { NoRevision, Sent, Taken, Refused };
 std::atomic<uint32_t> revision{NoRevision};
 Move revised{};
 std::atomic<const char*> reason{""}; // why it faulted
 Guide guide;
 struct AtomicProgress {
   std::atomic<uint32_t> seq{0},authorized{0},actual{0},rate{0},observedUs{0},terminal{0},flags{0},lineErrorMilli{0},feed{0},launchCount{0};
 } progress;
 // Application calls only after exclusive claim, with direction setup
 // and coordinates/limits validated. It cannot publish over old work.
 bool publish(const Move& leg,uint32_t now){
   if(state.load(std::memory_order_acquire)!=Empty||!leg.valid()||stopRequested.load(std::memory_order_acquire))return false;
   brakeBoundary.store(0,std::memory_order_relaxed);
   revision.store(NoRevision,std::memory_order_relaxed);
   command=leg;
   heartbeatUs.store(now,std::memory_order_relaxed);
   state.store(Published,std::memory_order_release);return true;
 }
 __attribute__((always_inline)) void withdraw(){stopRequested.store(1,std::memory_order_release);}
 // Planned abort: continue the supervised finite deceleration only
 // up to this travel boundary. STOP and lease outrank it.
 bool requestBrake(uint32_t boundary){
   if(!boundary||boundary>command.motor.target||state.load(std::memory_order_acquire)!=Owned)return false;
   brakeBoundary.store(boundary,std::memory_order_release);return true;
 }
 // Application only. One at a time, and not once it has to slow down.
 bool revise(const Move& next){
   if(!next.valid()||state.load(std::memory_order_acquire)!=Owned||stopRequested.load(std::memory_order_acquire)||
      brakeBoundary.load(std::memory_order_acquire)||revision.load(std::memory_order_acquire)!=NoRevision)return false;
   revised=next;
   revision.store(Sent,std::memory_order_release);return true;
 }
 void refresh(uint32_t now){
   if(!stopRequested.load(std::memory_order_acquire))
     heartbeatUs.store(now,std::memory_order_release);
 }
 __attribute__((always_inline)) bool validLease(uint32_t now)const{
   if(stopRequested.load(std::memory_order_acquire))return false;
   const uint32_t stamp=heartbeatUs.load(std::memory_order_acquire);
   // A producer may publish after the worker sampled now. Permit that
   // only by refreshing the worker timestamp before calling this rule;
   // an ambiguous modulo age fails closed.
   return uint32_t(now-stamp)<=leaseUs;
 }
 __attribute__((always_inline)) bool acquire(Move& leg){
   uint32_t expected=Published;
   if(!state.compare_exchange_strong(expected,Owned,std::memory_order_acq_rel))return false;
   leg=command;return true;
 }
 // Application only: take back a move that the worker has not started on.
 bool recall(){
   uint32_t expected=Published;
   if(!state.compare_exchange_strong(expected,Empty,std::memory_order_acq_rel))return false;
   stopRequested.store(0,std::memory_order_release);return true;
 }
 // Worker-only publication. Application never spins for a coherent
 // multiword observation; skip this cycle if interrupted by writer.
 __attribute__((always_inline)) void report(const Progress&p){
   const uint32_t s=progress.seq.load(std::memory_order_relaxed);
   progress.seq.store(s+1,std::memory_order_relaxed);
   std::atomic_thread_fence(std::memory_order_seq_cst);
   progress.authorized.store(p.authorized,std::memory_order_relaxed);
   progress.actual.store(p.actual,std::memory_order_relaxed);
   progress.rate.store(p.rate,std::memory_order_relaxed);
   progress.observedUs.store(p.observedUs,std::memory_order_relaxed);
   progress.terminal.store(p.terminal,std::memory_order_relaxed);
   progress.lineErrorMilli.store(uint32_t(p.lineErrorMilli),std::memory_order_relaxed);
   progress.feed.store(p.feed,std::memory_order_relaxed);
   progress.flags.store(unsigned(p.idle)|(unsigned(p.settled)<<1)|(unsigned(p.cancelled)<<2)|(unsigned(p.following)<<3)|(unsigned(p.launched)<<4)|(unsigned(p.turned)<<5),std::memory_order_relaxed);
   progress.launchCount.store(uint32_t(p.launchCount),std::memory_order_relaxed);
   progress.seq.store(s+2,std::memory_order_release);
 }
 bool snapshot(Progress& out)const{
   if(state.load(std::memory_order_acquire)==Empty)return false;
   const uint32_t s=progress.seq.load(std::memory_order_acquire);
   if(!s||(s&1U))return false;
   Progress p{};
   p.authorized=progress.authorized.load(std::memory_order_relaxed);
   p.actual=progress.actual.load(std::memory_order_relaxed);
   p.rate=progress.rate.load(std::memory_order_relaxed);
   p.observedUs=progress.observedUs.load(std::memory_order_relaxed);
   p.terminal=progress.terminal.load(std::memory_order_relaxed);
   const uint32_t bits=progress.flags.load(std::memory_order_relaxed);
   p.idle=bits&1;p.settled=bits&2;p.cancelled=bits&4;p.following=bits&8;p.launched=bits&16;p.turned=bits&32;
   p.launchCount=int32_t(progress.launchCount.load(std::memory_order_relaxed));
   p.lineErrorMilli=int32_t(progress.lineErrorMilli.load(std::memory_order_relaxed));
   p.feed=progress.feed.load(std::memory_order_relaxed);
   std::atomic_thread_fence(std::memory_order_acquire);
   if(s!=progress.seq.load(std::memory_order_acquire))return false;
   out=p;return true;
 }
 // Worker only, after an exact, quiet end. A
 // fault with ambiguous position cannot return ownership to stock H5.
 bool finish(const Progress& p,bool fault){
   if(state.load(std::memory_order_acquire)!=Owned)return false;
   Position pos{};
   if(!p.settled||!command.motor.terminal(p.authorized,p.terminal,p.actual,p.idle,p.cancelled,pos)){
     withdraw();state.store(Faulted,std::memory_order_release);return false;
   }
   report(p);state.store(fault?Faulted:Finished,std::memory_order_release);return true;
 }
 // Application only, after successful H5Ledger reconciliation. Faults
 // require explicit higher-level recovery, not another phase command.
 bool acknowledge(){
   if(state.load(std::memory_order_acquire)!=Finished)return false;
   progress.seq.store(0,std::memory_order_relaxed);
   stopRequested.store(0,std::memory_order_relaxed);
   state.store(Empty,std::memory_order_release);return true;
 }
};
} // namespace motion
