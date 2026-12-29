#pragma once
// The motion controller: one axis, one finite move, any mode. Included only by
// the motion worker, inside an unnamed namespace.
//
// A following move starts at the spindle angle the planner chose. From then on
// one rule sets the speed, for getting onto the line and staying there:
//   speed = spindle-matched speed + catch-up speed
// A move can also follow the other axis. The steps of that one are its encoder counts then.
enum class MotionStage { Idle, Waiting, Single, Running, Draining, Withdrawing, Complete, Fault };
struct MotionState {
 MotionStage state=MotionStage::Idle;
 // Slowest continuous speed, and its period. Below that the worker times each step.
 uint32_t runRate=0,runPeriod=0;
 float pace=0; // speed of single steps
 int64_t lastControlUs=0,lastSingleUs=0;
 float feed=0,feedAccel=0;
 double launchCount=0;
 int64_t startedUs=0;  // the last start from rest
 int64_t aheadSince=0; // at rest and too far along the line
 bool turned=false;    // ended because it has to go back
 bool begun=false,withdrawn=false,slowing=false,launchArmed=false,launched=false;
 bool ending=false; // slowing for the end harder than the usual limit
 const char* failure=nullptr;
};
struct MotionAxis:MotionState {
 using State=MotionStage;
 static constexpr uint32_t controlUs=3000,horizonUs=750,clockHz=40000000;
 static constexpr uint32_t minRunRate=1400; // puts at least one step in every grant
 static constexpr float reserveFactor=CatchUp::reserveFactor;
 uint32_t lowTicks=0,gapTicks=0; // of each step, for all moves
 Move move{};
 Spec spec{};
 Axis axis{};
 MotionAxis* all=nullptr;   // the axes, in the order of their numbers
 MotionAxis* other=nullptr; // the one that this move follows
 // Where the tool is, for an axis that follows this one. `steps` of this move, a fraction of the
 // next one, and how fast it goes.
 struct Lead{int64_t time=0;double steps=0;float rate=0,accel=0;} lead;
 MotionAxis()=default;
 MotionAxis(const MotionAxis&)=delete;
 MotionAxis& operator=(const MotionAxis&)=delete;

 bool fail(const char* why){
   if(!failure)failure=why;
   // No renewal or restart after a fault. A grant already made is finite.
   state=State::Fault;return false;
 }
 // What the executor accepts. The slowest continuous speed too, even if its period was rounded down.
 IRAM_ATTR uint32_t highestRate(const Move& m)const{
   const uint32_t slowest=runRate+runRate/200+1;
   return m.maxRate>slowest?m.maxRate:slowest;
 }
 // A position that loop() moves already keeps to the limits of the axis. At a corner it changes the speed
 // at once, by no more than the start speed, and the pulses have to do that too.
 static constexpr uint32_t atOnce=4000000;
 IRAM_ATTR void setSlew(const Move& m){
   spec.accel[axis.i]=m.source==Move::Guide?atOnce:m.acceleration;spec.decel[axis.i]=m.source==Move::Guide?atOnce:m.deceleration;
 }
 // The hardware is attached. Take a new move once the last one is finished.
 IRAM_ATTR bool begin(const Move& m){
   if((state!=State::Idle&&state!=State::Complete)||begun||!m.valid())return false;
   static_cast<MotionState&>(*this)=MotionState{};
   const unsigned index=axis.i;
   move=m;pace=m.startRate;lead=Lead{};other=all+m.lead;
   if(move.endDeceleration<move.deceleration)move.endDeceleration=move.deceleration;
   runRate=m.startRate>minRunRate?m.startRate:minRunRate;runPeriod=period(runRate,clockHz);
   if(runPeriod<lowTicks+gapTicks||runPeriod>horizonUs*(clockHz/1000000))return fail("START_RATE");
   spec=Spec{horizonUs,clockHz,lowTicks,{},{},{},{},{}};
   spec.target[index]=m.motor.target;spec.maxRate[index]=highestRate(m);spec.startRate[index]=runRate;
   setSlew(m);
   if(!axis.rearm(spec))return fail(axis.reason);
   begun=true;state=State::Waiting;return true;
 }
 IRAM_ATTR bool terminalExact()const{
   return begun&&!axis.running&&axis.pcStarted&&axis.total==axis.terminalCount&&
     axis.total==axis.lookaheadEnd()&&axis.readCounter()==int(axis.total)&&axis.high();
 }
 IRAM_ATTR bool observe(){
   if(!begun||state==State::Idle)return false;
   if(axis.running&&!axis.finishIfEnded())return fail(axis.reason);
   if(axis.running||state==State::Waiting||state==State::Complete)return state!=State::Fault;
   return ended();
 }
 // The output has stopped. Decide whether that was planned.
 IRAM_ATTR bool ended(){
   if(state==State::Fault)return false;
   if(!terminalExact())return fail("TERMINAL_COUNT");
   if(axis.total==axis.target()&&(!withdrawn||slowing)&&state!=State::Withdrawing){
     // The last step must be at a speed the axis can stop from, give or take 3 steps.
     const float last=state==State::Single?pace:float(clockHz)/float(axis.p),start=float(move.startRate);
     if(!slowing&&!deadStop()&&!move.abruptEnd&&last>1.1f*start+20.f&&last*last>start*start+6.f*float(move.endDeceleration))return fail("END_SPEED");
     state=State::Complete;
   }else if(state==State::Withdrawing){state=State::Complete;}
   else if(state==State::Single){state=State::Waiting;}
   else if(state==State::Draining){state=State::Waiting;pace=float(runRate);lastSingleUs=axis.lastEnd;}
   else{++axis.underruns;return fail("UNEXPECTED_UNDERRUN");}
   return true;
 }
 IRAM_ATTR int64_t refillLead(int64_t now)const{
   return state==State::Running?axis.refillOrderLead(now):INT64_MAX;
 }
 // Only after STOP, heartbeat and spindle checks on this wake.
 IRAM_ATTR bool renew(int64_t wakeAt){
   if(state!=State::Running)return state!=State::Fault;
   if(!axis.running)return fail("NOT_RUNNING");
   if(!axis.service(esp_timer_get_time(),wakeAt))return fail(axis.reason);
   if(axis.guardRefusals||axis.maxEdgeExcess||axis.accelViolations)return fail("EXECUTOR_GATE");
   return true;
 }
 // On every wake, before the axis that follows this one looks. The period of the steps is known
 // exactly, and the count says which step it is.
 IRAM_ATTR void track(int64_t now){
   const uint32_t made=axis.running?axis.observedTotal:axis.total,taken=move.takeUp;
   const int64_t at=axis.running&&axis.pcReadAfter>=startedUs?(axis.pcReadBefore+axis.pcReadAfter)/2:now;
   float rate=0,accel=0;
   if(made>=taken&&begun&&(axis.starts||axis.running)){
     if(axis.running&&(state==State::Running||state==State::Draining)){
       rate=float(clockHz)/float(axis.p);
       if(state==State::Running){
         accel=(float(clockHz)/float(axis.trackingGoal)-rate)*(1.e6f/float(controlUs));
         const float up=float(move.acceleration),down=-float(move.endDeceleration==Move::deadStop?move.deceleration:move.endDeceleration);
         if(accel>up)accel=up;
         if(accel<down)accel=down;
       }
     }else if(state==State::Single||state==State::Waiting){
       // Single steps. Slower than its start speed, they come when they are due.
       rate=move.follow&&feed<pace?feed:pace;
       if(!(rate>0)||float(now-lastSingleUs)*rate>2.e6f)rate=0;
     }
   }
   const double least=made>taken?double(made-taken):0.;
   double steps=lead.steps+double(lead.rate)*double(at-lead.time)*1.e-6;
   if(!(rate>0)||steps<least)steps=least;
   else if(steps>least+1.)steps=least+1.;
   lead={at,steps,rate,accel};
 }
 __attribute__((always_inline)) double toolAt(int64_t at)const{
   const double steps=lead.steps+double(lead.rate)*double(at-lead.time)*1.e-6;
   return double(move.toolStart)+(move.motor.direction<0?-steps:steps);
 }
 // Position, speed and acceleration of what this move follows.
 IRAM_ATTR double sourceAt(const SpindleTracker& spindle,int64_t at)const{
   if(move.source==Move::Guide)return guide.pos+double(guide.speed)*double(guideAge(at))*1.e-6;
   return move.source==Move::OtherAxis?other->toolAt(at):spindle.position(at*10);
 }
 IRAM_ATTR float sourceSpeed(const SpindleTracker& spindle,int64_t at)const{
   if(move.source==Move::Guide)return guide.speed*float(move.stepsPerCount);
   if(move.source==Move::Spindle)return float(spindle.velocity(at*10)*move.stepsPerCount);
   return (other->move.motor.direction<0?-other->lead.rate:other->lead.rate)*float(move.stepsPerCount);
 }
 IRAM_ATTR float sourceAcceleration(const SpindleTracker& spindle,int64_t at)const{
   if(move.source==Move::Guide)return guide.accel*float(move.stepsPerCount);
   if(move.source==Move::Spindle)return float(spindle.acceleration(at*10)*move.stepsPerCount);
   return (other->move.motor.direction<0?-other->lead.accel:other->lead.accel)*float(move.stepsPerCount);
 }
 __attribute__((always_inline)) bool followsSpindle()const{return move.follow&&move.source==Move::Spindle;}
 // loop() has changed the speed at once, so don't wait for the next regular look.
 float guideSpeed=0;
 IRAM_ATTR bool corner()const{
   const float change=guide.speed-guideSpeed;
   return move.source==Move::Guide&&(change<0?-change:change)*16.f>float(move.startRate);
 }
 // The latest position from loop(). If that is late, it doesn't go on for long.
 motion::Guide::Sample guide{};
 IRAM_ATTR int32_t guideAge(int64_t at)const{const int32_t age=int32_t(uint32_t(at)-guide.us);return age>5000?5000:age;}
 // Before it looks at what it follows.
 IRAM_ATTR void lookAhead(const CommandSlot& slot){
   if(move.source==Move::OtherAxis)other->track(esp_timer_get_time());
   else if(move.source==Move::Guide){motion::Guide::Sample s;if(slot.guide.read(s))guide=s;}
 }
 // Where the motor belongs at this spindle position, in steps along this move.
 __attribute__((always_inline)) double travelAt(double count)const{
   const double tool=(count-launchCount)*move.stepsPerCount+move.lineTravel;
   return tool>0?tool+double(move.takeUp):tool;
 }
 // True once the spindle has passed the launch angle. If that pass was more
 // than 1 ms and more than a count ago, wait for the next one, except at a low speed.
 IRAM_ATTR bool launch(const SpindleTracker& spindle,int64_t now){
   if(launched)return true;
   if(move.resume){launchCount=move.lineCount;return launched=true;}
   const double count=spindle.position(now*10);
   if(!launchArmed){
     const int64_t turn=move.countsPerTurn,next=int64_t(move.launchAfter)+1-int64_t(move.launchAngle);
     launchCount=double(int64_t(move.launchAngle)+(next>0?(next+turn-1)/turn:next/turn)*turn);
     launchArmed=true;
   }
   // Before the start only the angle matters.
   if(count<launchCount-double(move.countsPerTurn))launchCount-=double(move.countsPerTurn);
   if(count<launchCount)return false;
   const double late=spindle.velocity(now*10)*.001;
   if(count-launchCount>(late>1.?late:1.)&&(late*1000.*move.stepsPerCount>double(move.startRate)||count-launchCount>=double(move.countsPerTurn))){
     launchCount+=double(move.countsPerTurn);return false;
   }
   launched=true;return true;
 }
 IRAM_ATTR bool deadStop()const{return move.endDeceleration==Move::deadStop;}
 // Fastest speed from which the axis can still slow to its start speed by the
 // end, allowing for one control interval and the steps already granted.
 IRAM_ATTR float endSpeed(float speed)const{
   if(deadStop())return float(move.maxRate);
   const uint32_t ahead=uint32_t(speed*float(controlUs+horizonUs)*1.e-6f)+3;
   const uint32_t left=axis.target()-axis.total;
   const float room=left>ahead?float(left-ahead):0.f;
   if(!(room>0))return float(move.startRate);
   const float limit=CatchUp::root(float(move.startRate)*move.startRate+2.f*reserveFactor*float(move.endDeceleration)*room);
   return limit>float(move.startRate)?limit:float(move.startRate);
 }
 // Faster than it can stop from at once.
 IRAM_ATTR bool fast()const{return state==State::Running&&(axis.p<runPeriod||runRate>move.startRate);}
 IRAM_ATTR bool control(const SpindleTracker& spindle,int64_t now){
   if(state==State::Complete||state==State::Withdrawing||state==State::Draining||state==State::Single)return true;
   if(state==State::Fault||state==State::Idle)return false;
   const bool running=state==State::Running;
   if(running&&slowing){
     if(axis.p<runPeriod)return axis.setTrackingGoal(runPeriod,now)||fail(axis.reason);
     if(runRate==move.startRate)return withdraw();
     return drain();
   }
   // Between single steps there is time to look on every wake.
   if(running&&now-lastControlUs<controlUs&&!corner())return true;
   lastControlUs=now;guideSpeed=guide.speed;
   float desired=float(move.maxRate),error=0;
   if(move.follow&&!slowing){
     if(move.source==Move::Spindle&&(!spindle.ready||spindle.fault))return fail("NO_SPINDLE_MODEL");
     const int64_t at=running?(axis.pcReadBefore+axis.pcReadAfter)/2:now;
     // Below 0 while the spindle turns the other way than this move. It slows down then.
     feed=sourceSpeed(spindle,now);
     feedAccel=sourceAcceleration(spindle,now);
     // Back before the start without a step: wait for the angle again.
     if(launched&&!move.resume&&!axis.starts&&spindle.position(now*10)<launchCount-SpindleTracker::turnedCounts)launched=false;
     if(!launch(spindle,now))return true;
     error=float(travelAt(sourceAt(spindle,at))-double(running?axis.observedTotal:axis.total));
     if(!running&&hasToTurn(error,now))return true;
     float extra=CatchUp::speed(error,float(move.acceleration),float(move.deceleration),feedAccel);
     if(move.source==Move::Guide){const float most=float(move.startRate);extra=extra>most?most:extra<-most?-most:extra;}
     desired=feed+extra;
     // Once started, keep moving: at least the start speed, unless the spindle
     // itself is slower than that.
     const float least=feed>=float(move.startRate)?float(move.startRate):0.f;
     if(desired<least)desired=least;
     if(desired>float(move.maxRate))desired=float(move.maxRate);
   }
   if(slowing)desired=float(move.startRate);
   const float current=axis.running?float(clockHz)/float(axis.p):pace;
   // Fastest it could be going before the next adjustment.
   float soon=current+float(move.acceleration)*(controlUs*1.e-6f);
   if(soon>desired||move.source==Move::Guide)soon=desired;
   const float end=endSpeed(current>soon?current:soon);
   if(desired>end){
     desired=end;
     // From here on it only gets slower, so the higher limit can stay.
     if(!ending&&move.endDeceleration>move.deceleration&&move.source!=Move::Guide){ending=true;spec.decel[axis.i]=move.endDeceleration;}
   }
   if(running){
     // Too slow for continuous steps: slow to the lowest continuous speed and drain.
     const float stay=runRate>move.startRate?.95f:.8f;
     if(desired<stay*float(runRate)&&axis.p>=runPeriod)return drain();
     const uint32_t fastest=(clockHz+move.maxRate-1)/move.maxRate;
     uint32_t goal=desired>float(runRate)?uint32_t(float(clockHz)/desired+.5f):runPeriod;
     if(goal<fastest)goal=fastest;
     if(goal>runPeriod)goal=runPeriod;
     return axis.setTrackingGoal(goal,now)||fail(axis.reason);
   }
   if(slowing&&pace<=float(move.startRate))return withdraw();
   return step(desired,error,now);
 }
 // At rest, but further along than the spindle. A move only goes one way, so this one ends, and
 // the planner sends the next one back. Only beyond the jitter of an encoder.
 IRAM_ATTR bool hasToTurn(float error,int64_t now){
   const float jitter=float(move.stepsPerCount<0?-move.stepsPerCount:move.stepsPerCount)*float(move.jitter);
   if(error>-(jitter+1.f)||(!axis.starts&&!move.resume)){aheadSince=0;return false;}
   if(!aheadSince){aheadSince=now;return true;}
   if(now-aheadSince<5000)return true;
   turned=true;return withdraw();
 }
 // Not running: start running, or make one step if it is time for it.
 IRAM_ATTR bool step(float desired,float error,int64_t now){
   const float lowest=float(move.startRate);
   const bool owed=desired>=lowest;
   if(!owed&&!(move.follow&&error>=1.f))return true;
   // Each step may change the speed by what the axis can do over one step.
   const float faster=2.f*float(move.acceleration),slower=2.f*float(ending?move.endDeceleration:move.deceleration);
   if(!axis.starts||float(now-lastSingleUs)*lowest>2.e6f)pace=lowest; // at rest
   float next=owed?desired:lowest;
   const float up=CatchUp::root(pace*pace+faster);
   const float down=pace*pace>slower+lowest*lowest?CatchUp::root(pace*pace-slower):lowest;
   if(!axis.starts)next=lowest;
   else if(next>up)next=up;
   else if(next<down)next=down;
   const int64_t gap=int64_t(1.e6f/next);
   // Nearest wake.
   if(axis.starts&&now+50<lastSingleUs+gap)return true;
   if(owed&&desired>=float(runRate)&&next>=.99f*float(runRate)){
     if(!axis.start(now,true))return fail(axis.reason);
     startedUs=esp_timer_get_time();state=State::Running;return true;
   }
   // Keep the rhythm, so that the 100 us wakes average out.
   const int64_t due=lastSingleUs+gap;
   lastSingleUs=axis.starts&&now-due<200?due:now;pace=next;
   if(!axis.start(now,true,true))return fail(axis.reason);
   startedUs=esp_timer_get_time();state=State::Single;return true;
 }
 IRAM_ATTR bool drain(){
   if(!axis.shorten())return fail(axis.reason);
   state=State::Draining;return true;
 }
 // Go on as another move in the same direction, from the same starting point, without a stop.
 // Only the steps that haven't been granted change. False if it is too late for that.
 IRAM_ATTR bool revise(const Move& next){
   if(!begun||slowing||withdrawn||next.follow!=move.follow||(next.follow&&(!next.resume||!launched))||
      next.motor.direction!=move.motor.direction||
      (state!=State::Running&&state!=State::Waiting&&state!=State::Single&&state!=State::Draining))return false;
   const uint32_t end=axis.lookaheadEnd();
   if(next.motor.target<=end)return false;
   // The last steps are out already, and it may stop before more can be granted. Then it ends here, and the
   // planner starts another move.
   if(axis.running&&state==State::Running&&end==axis.target()&&axis.guardLead(esp_timer_get_time())<int64_t(guardUs+wakeUs))return false;
   const float speed=axis.running?float(clockHz)/float(axis.p):pace,start=float(next.startRate);
   const uint32_t hard=next.endDeceleration<next.deceleration?next.deceleration:next.endDeceleration;
   if(hard!=Move::deadStop&&speed>start){
     const float room=float(next.motor.target-axis.total)-speed*float(controlUs+horizonUs)*1.e-6f-3.f;
     if(!(room>0)||speed*speed>start*start+2.f*reserveFactor*float(hard)*room)return false;
   }
   const uint32_t rate=next.startRate>minRunRate?next.startRate:minRunRate,slowest=period(rate,clockHz);
   if(slowest<lowTicks+gapTicks||slowest>horizonUs*(clockHz/1000000))return false;
   move=next;move.endDeceleration=hard;other=all+next.lead;
   runRate=rate;runPeriod=slowest;ending=false;aheadSince=0;
   const unsigned index=axis.i;
   spec.target[index]=next.motor.target;spec.maxRate[index]=highestRate(next);spec.startRate[index]=rate;
   setSlew(next);
   if(next.follow)launchCount=next.lineCount;
   lastControlUs=0; // look at once
   return true;
 }
 // Planner's controlled stop: slow at the axis limit, never past `boundary`.
 IRAM_ATTR bool slowWithin(uint32_t boundary){
   if(slowing)return true;
   if(!boundary||boundary>move.motor.target||axis.lookaheadEnd()>boundary)return fail("STOP_BOUNDARY");
   if(state!=State::Running&&(!axis.starts||runRate==move.startRate))return withdraw();
   slowing=withdrawn=true;spec.target[axis.i]=boundary;return true;
 }
 // Stop renewing. At most the steps already granted still come out.
 IRAM_ATTR bool withdraw(){
   withdrawn=true;
   if(state==State::Complete)return true;
   if(!begun)return fail("WITHDRAW_NO_AXIS");
   if(axis.running&&!axis.shorten())return fail(axis.reason);
   state=State::Withdrawing;
   if(!axis.running){
     if(axis.starts&&!terminalExact())return fail("TERMINAL_COUNT");
     state=State::Complete;
   }
   return true;
 }
 // The exact count is confirmed and the axis can take another move.
 IRAM_ATTR bool finishVerified(){
   if(state!=State::Complete||!begun||(axis.starts&&!terminalExact()))return false;
   begun=false;return !axis.failed;
 }
};

// Runs all axes from one 100 us wake: count, check permission, renew, then
// adjust speed. An axis can take a new move while the other one runs. Nothing
// here depends on the mode or takes an H5 lock.
struct MotionService {
 struct Channel {
   MotionAxis* motion=nullptr;
   CommandSlot* slot=nullptr;
   int64_t lastReportUs=0,quietSince=0;
   bool draining=false,done=false,settled=false;
   const char* fault=nullptr;
 };
 Channel channels[axisCount]{};
 SpindleTracker& spindle;
 int64_t lastFitUs=0;
 bool stopping=false;
 const std::atomic<bool>& edges; // whether encoder edges are timed
 MotionService(SpindleTracker& s,const std::atomic<bool>& e):spindle(s),edges(e){}
 IRAM_ATTR bool followsSpindle(unsigned index)const{return channels[index].motion&&channels[index].motion->followsSpindle();}
 IRAM_ATTR bool bind(unsigned index,MotionAxis& m,CommandSlot& slot){
   if(index>=axisCount||channels[index].motion||stopping||slot.state.load(std::memory_order_acquire)!=CommandSlot::Owned||
      m.axis.i!=index||m.state!=MotionAxis::State::Waiting)return false;
   channels[index].motion=&m;channels[index].slot=&slot;return true;
 }
 // Forget a finished move so the axis can be bound again.
 IRAM_ATTR void clear(unsigned index){channels[index]=Channel{};}
 IRAM_ATTR bool idle()const{for(const auto& c:channels)if(c.motion)return false;return true;}
 // Bad readings of the spindle only matter to a move that follows it.
 IRAM_ATTR bool anyFollowsSpindle()const{for(unsigned i=0;i<axisCount;++i)if(followsSpindle(i))return true;return false;}
 IRAM_ATTR bool active(const Channel& c)const{return c.motion&&!c.done;}
 void cancelAll(const char* reason,bool fault){
   stopping=true;
   for(auto& c:channels)if(active(c)){
     if(fault&&!c.fault)c.fault=reason;
     c.slot->withdraw();
     if(!c.draining){
       c.draining=true;
       if(!c.motion->withdraw()&&!c.fault)c.fault=c.motion->failure;
     }
   }
 }
 // STOP and the main-loop heartbeat gate every renewal of every move.
 IRAM_ATTR bool permitted(const Channel& c)const{
   return c.draining||c.motion->state==MotionAxis::State::Complete||c.slot->validLease(uint32_t(esp_timer_get_time()));
 }
 IRAM_ATTR CommandSlot::Progress progress(const Channel& c)const{
   const auto& a=c.motion->axis;const Move& m=c.motion->move;
   // Nothing reads the counter while the axis waits at rest, but its position
   // is exact, so the report is as of now. The same goes for pulses that have just started, when
   // the last reading is from before.
   const int64_t rest=a.running&&a.pcReadAfter>=c.motion->startedUs?0:esp_timer_get_time();
   CommandSlot::Progress p{a.lookaheadEnd(),a.total,c.motion->state==MotionAxis::State::Running?(a.s->clock+a.p/2)/a.p:uint32_t(c.motion->pace),
     uint32_t(rest?rest:a.pcReadAfter),a.terminalCount,false,false,c.motion->withdrawn};
   p.launched=c.motion->launched;p.launchCount=int32_t(c.motion->launchCount);p.turned=c.motion->turned;
   if(m.follow&&(m.source!=Move::Spindle||(spindle.ready&&!spindle.fault))&&a.starts&&a.pcReadAfter>=a.pcReadBefore){
     const float error=float(c.motion->travelAt(c.motion->sourceAt(spindle,rest?rest:(a.pcReadBefore+a.pcReadAfter)/2))-double(rest?a.total:a.observedTotal));
     if(error>-1.e6f&&error<1.e6f&&c.motion->launched){
       p.lineErrorMilli=int32_t(error*1000.f);p.feed=c.motion->feed>0?uint32_t(c.motion->feed+.5f):0;p.following=true;
     }
   }
   return p;
 }
 IRAM_ATTR void settle(Channel& c,int64_t now){
   auto& m=*c.motion;
   // Require an independent, stable count and idle output before hand-back.
   if(!m.terminalExact()&&m.axis.starts){c.fault="QUIET_COUNT";m.fail(c.fault);c.slot->withdraw();return;}
   if(!c.quietSince){c.quietSince=now;return;}
   if(now-c.quietSince<10000)return;
   auto p=progress(c);p.idle=true;
   if(!m.finishVerified()){c.fault="FINISH";m.fail(c.fault);c.slot->withdraw();return;}
   p.settled=c.settled=true;
   // The count is exact even if the move was cut short. The planner sees where it ended.
   if(!c.slot->finish(p,m.failure!=nullptr)){c.slot->reason.store(m.failure?m.failure:"HANDOFF");if(!c.fault)c.fault="HANDOFF";}
   c.done=true;
 }
 // Returns true when every bound move is finished.
 IRAM_ATTR bool wake(int64_t wakeAt,bool stop){
   bool any=false,follow=false,fast=false;
   for(auto& c:channels)if(active(c)){
     any=true;follow|=c.motion->followsSpindle()&&c.motion->state!=MotionAxis::State::Complete;
     fast|=c.motion->followsSpindle()&&c.motion->fast();
     if(!c.motion->observe()&&!c.draining){cancelAll(c.motion->failure,true);break;}
   }
   if(!any)return true;
   bool requested=false;
   for(const auto& c:channels)if(active(c)&&c.slot->stopRequested.load(std::memory_order_acquire))requested=true;
   if(stop||requested)cancelAll(stop?"STOP":"WITHDRAW",false);
   // Only a move that follows the spindle depends on it.
   if(!spindle.observe(esp_timer_get_time(),edges.load(std::memory_order_acquire),fast&&!stopping)&&follow&&!stopping)
     cancelAll(spindle.fault?spindle.fault:"SPINDLE",true);
   if(!stopping){
     // The one that needs its steps first goes first.
     const int64_t now=esp_timer_get_time();
     unsigned order[axisCount],count=0;int64_t leads[axisCount];
     for(unsigned i=0;i<axisCount;++i)if(active(channels[i])){
       const int64_t lead=channels[i].motion->refillLead(now);
       unsigned at=count++;
       for(;at>0&&leads[at-1]>lead;--at){leads[at]=leads[at-1];order[at]=order[at-1];}
       leads[at]=lead;order[at]=i;
     }
     for(unsigned n=0;n<count;++n){
       auto& c=channels[order[n]];
       if(!permitted(c)){cancelAll("HEARTBEAT",true);break;}
       if(c.slot->revision.load(std::memory_order_acquire)==CommandSlot::Sent){
         const Move& next=c.slot->revised;
         // To follow the spindle after something else, its readings have to be good already.
         const bool ready=!next.follow||next.source!=Move::Spindle||c.motion->followsSpindle()||spindle.usable();
         const bool taken=ready&&c.motion->revise(next);
         if(taken)c.slot->command=c.slot->revised;
         c.slot->revision.store(taken?CommandSlot::Taken:CommandSlot::Refused,std::memory_order_release);
       }
       const uint32_t boundary=c.slot->brakeBoundary.load(std::memory_order_acquire);
       if(boundary&&!c.motion->slowWithin(boundary)){cancelAll(c.motion->failure,true);break;}
       if(!c.motion->renew(wakeAt)){cancelAll(c.motion->failure,true);break;}
     }
   }
   if(!stopping){
     const int64_t now=esp_timer_get_time();
     if(!lastFitUs||now-lastFitUs>=MotionAxis::controlUs){
       lastFitUs=now;
       if(!spindle.fit()&&follow)cancelAll("NO_SPINDLE_MODEL",true);
     }
     for(auto& c:channels)if(active(c)&&!stopping){
       c.motion->lookAhead(*c.slot);
       if(!permitted(c)){cancelAll("HEARTBEAT",true);break;}
       if(!c.motion->control(spindle,esp_timer_get_time()))cancelAll(c.motion->failure,true);
     }
   }
   bool finished=true;
   for(auto& c:channels)if(active(c)){
     const int64_t now=esp_timer_get_time();
     if(c.motion->state==MotionAxis::State::Fault){
       // Stays exclusively owned. Never guess a position.
       if(!c.motion->axis.running||!c.motion->axis.finishIfEnded()||!c.motion->axis.running){
         if(c.motion->failure)c.slot->reason.store(c.motion->failure);
         c.slot->withdraw();c.slot->state.store(CommandSlot::Faulted,std::memory_order_release);c.done=true;
       }
     }else{
       if(!c.lastReportUs||now-c.lastReportUs>=MotionAxis::controlUs){c.slot->report(progress(c));c.lastReportUs=now;}
       if(c.motion->state==MotionAxis::State::Complete)settle(c,now);
     }
     finished&=c.done;
   }
   return finished;
 }
};
