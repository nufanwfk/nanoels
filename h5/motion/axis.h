#pragma once
#include "period_slew.h"
// One axis of finite pulse output. It owns pulse
// timing, the exact step ledger and speed changes within the axis limits. It
// knows nothing about spindles, paths or modes.
constexpr uint32_t maxLoop=1023,eof=0x80008000U,wakeUs=100;
constexpr uint32_t guardUs=20; // least time left on a grant when it is renewed
constexpr uint32_t plentyUs=500; // with more left than this, renewing can wait for the next wake

static portMUX_TYPE commitMux=portMUX_INITIALIZER_UNLOCKED;
struct Spec {
 uint32_t horizon,clock,low;
 uint32_t target[3],maxRate[3],startRate[3],accel[3],decel[3];
};
bool ok(esp_err_t rc,const char*){return rc==ESP_OK;}
void fence(){asm volatile("memw" ::: "memory");}
uint32_t period(uint32_t hz,uint32_t clock){return (clock+hz/2)/hz;}
uint32_t elapsed(int64_t now,int64_t then){return uint32_t(now>then?now-then:0);}
struct Axis {
 const Spec* s=nullptr;unsigned i=0;int ch=-1;uint32_t mask=0;
 // All bench clocks are integral MHz. A loop contains <=1023 periods,
 // each <=65534 ticks; even the extra guard interval fits in uint32_t.
 // These exact divisions replace repeated 64-bit divisions in service.
 uint32_t ticksPerUs=0,horizonTicks=0,lowTicks=0;
 uint32_t ceilTicksUs(uint32_t ticks)const{return (ticks+ticksPerUs-1)/ticksPerUs;}
 uint32_t permitted(uint32_t pp)const{return horizonTicks/pp;}
 bool freshObservation=false;
 uint32_t serviceReuse=0,serviceRefresh=0,maxReuseAgeUs=0,commitExtraPulses=0,firstService=0;

 rmt_channel_handle_t tx=nullptr;pcnt_unit_handle_t pc=nullptr;pcnt_channel_handle_t edge=nullptr;
 bool txEnabled=false,pcEnabled=false,pcStarted=false,running=false;
 // base is the count of completed step pulses when the RMT loop counter was
 // last zeroed, limit the finite grant from there. hwLimit is the register.
 uint32_t base=0,limit=0,hwLimit=0,total=0,p=0,priorP=0,requestedPeriod=0;
 uint32_t resets=0,resetDeferred=0,resetRetries=0;
 int64_t lastSample=0,edgeEarliest=0,edgeDetected=0,lastEditUs=0;
 bool hadSample=false;
 int64_t sampleBefore=0,sampleAfter=0,requestAt=0,rateAppliedAt=0;
 int64_t pcReadBefore=0,pcReadAfter=0;
 uint32_t observedTotal=0,accelViolations=0;float maxAppliedSlew=0;
 uint32_t samples=0,commitReads=0,refillSkipped=0,requests=0,applied=0,superseded=0,
   maxRequestUs=0,lateRequests=0;
 // Requests resolved by either live edit or subsequent natural rollover.
 // A new request matching the current period supersedes an unserved one.
 IRAM_ATTR void request(uint32_t pp,int64_t now){
   if(pp==requestedPeriod)return;
   if(requestedPeriod!=p)++superseded;
   requestedPeriod=pp;requestAt=pp!=p?now:0;
   if(pp!=p)++requests;
 }
 IRAM_ATTR void markApplied(int64_t now){
   if(requestAt){const uint32_t lag=elapsed(now,requestAt);
     maxRequestUs=max(maxRequestUs,lag);if(lag>1000)++lateRequests;
     ++applied;requestAt=0;
   }
   rateAppliedAt=now;
 }
 // The controller sets a speed goal; the executor approaches it within the
 // axis limits. No extra interrupt, wake or per-pulse work.
 uint32_t trackingGoal=0,trackingNext=0,trackingMaxPeriod=0;
 int64_t trackingDue=0;
 // A longer period is slower. Slowing and speeding up have separate limits.
 IRAM_ATTR uint32_t slewLimit(uint32_t from,uint32_t to)const{return to>from?s->decel[i]:s->accel[i];}
 IRAM_ATTR bool planTrackingStep(int64_t now){
   const auto step=nextPeriodSlew(s->clock,slewLimit(p,trackingGoal),p,trackingGoal);
   if(!step.period||step.waitUs>uint64_t(INT64_MAX-rateAppliedAt))return fail("TRACK_SLEW_PLAN");
   trackingNext=step.period;trackingDue=max(now,rateAppliedAt+int64_t(step.waitUs));
   // A changed goal can cancel a previously due but unpublished edit.
   // Do not restart a matching pending edit or its lateness measurement.
   if(requestedPeriod!=p&&requestedPeriod!=trackingNext)request(p,now);
   return true;
 }
 IRAM_ATTR bool setTrackingGoal(uint32_t pp,int64_t now){
   const uint32_t maxP=trackingMaxPeriod;
   // maxP+1 is an unrepresentable slow-goal sentinel, never a hardware
   // request. Preserve acceleration-limited approach to the legal
   // range boundary; fail if the next due edit would leave it.
   if(pp<=lowTicks||pp>maxP+1||
      uint64_t(pp)*s->maxRate[i]<s->clock)return fail("TRACK_GOAL_RANGE");
   if(pp==trackingGoal)return true;
   trackingGoal=pp;
   return planTrackingStep(now);
 }
 uint32_t starts=0,rollovers=0,underruns=0,extensions=0,rateWrites=0,rateDeferred=0,
   guardRefusals=0,shortens=0,terminalCount=0,refusedLead=UINT32_MAX,maxAhead=0,maxEndAhead=0,
   maxEdgeExcess=0,maxCommitUs=0,maxRate=0, minRate=UINT32_MAX,maxTerminalDelay=0,maxEpoch=0;
 // Refill deadline diagnostics: use the existing guard and commit
 // timestamps. Keep the live register publication and authorization math
 // unchanged. Gap is between renewals within an epoch, not a rollover.
 uint32_t refillAttempts=0,refillRefusals=0,minRefillLead=UINT32_MAX,
   minAcceptedRefillLead=UINT32_MAX,minRefillAt=0,maxWakeToRefillUs=0,maxRefillGapUs=0;
 uint32_t optionalRateDeferrals=0,rateOnlyRefusals=0,minOptionalLead=UINT32_MAX;
 int64_t lastRefillAt=0;
 uint64_t commitUs=0;uint32_t stalls=0;bool failed=false;const char* reason="NONE";
 uint32_t firstRestartPeriod=0,withdrawPrior=0,withdrawLimit=0,withdrawAt=0;
 int64_t firstStart=0,lastEnd=0;
 // Cross-check finite burst start/terminal counts with PCNT. Accumulated
 // counter is never cleared after allocation, including across recovery.
 struct FaultSnapshot {
   int64_t at=0;
   int32_t pcnt=-1;
   uint32_t raw=0,triggerRaw=0,enabled=0,conf=0,lim=0,status=0,sync=0,sys=0,mem0=0,mem1=0,level=0;
 } fault;
 bool fail(const char* why,uint32_t triggerRaw=0){
   if(!failed){
     failed=true;reason=why;
     fault.at=esp_timer_get_time();
     if(ch>=0 && ch<4){
       fault.triggerRaw=triggerRaw;fault.raw=RMT.int_raw.val;
       fault.enabled=RMT.int_ena.val;fault.conf=RMT.chnconf0[ch].val;
       fault.lim=RMT.chn_tx_lim[ch].val;fault.status=RMT.chnstatus[ch].val;
       fault.sync=RMT.tx_sim.val;fault.sys=RMT.sys_conf.val;
       fault.mem0=RMTMEM[ch][0];fault.mem1=RMTMEM[ch][1];
       fault.level=gpio_get_level(pins[i]);
     }
     if(pcStarted)fault.pcnt=readCounter();
   }
   return false;
 }
 // Direct input register read; gpio_get_level() runs from flash.
 volatile uint32_t* inputReg=nullptr;uint32_t inputMask=0;
 IRAM_ATTR bool high()const{return (*inputReg&inputMask)!=0;}
 uint32_t target()const{return s->target[i];}
 uint32_t lookaheadEnd()const{return base+limit;}
 IRAM_ATTR bool done()const{return ch>=0&&(RMT.int_raw.val&(RMT_LL_EVENT_TX_DONE(ch)|RMT_LL_EVENT_TX_LOOP_END(ch)));}
 IRAM_ATTR bool err()const{return ch>=0&&(RMT.int_raw.val&RMT_LL_EVENT_TX_ERROR(ch));}
 IRAM_ATTR int readCounter()const{int v=-1;if(pcnt_unit_get_count(pc,&v)!=ESP_OK)return -1;return v;}
 // Claim the pulse and counter hardware once, with nothing moving. Setting it
 // up takes too long to do while another axis runs.
 bool attach(unsigned index,uint32_t clock){
   i=index;
   const unsigned pin=unsigned(pins[i]);
   inputReg=reinterpret_cast<volatile uint32_t*>(pin<32?GPIO_IN_REG:GPIO_IN1_REG);inputMask=1UL<<(pin&31);
   rmt_tx_channel_config_t txc{};txc.gpio_num=pins[i];txc.clk_src=RMT_CLK_SRC_APB;txc.resolution_hz=clock;
   txc.mem_block_symbols=48;txc.trans_queue_depth=1;txc.flags.io_loop_back=true;txc.flags.init_level=1;
   if(!ok(rmt_new_tx_channel(&txc,&tx),"TX allocate")||!ok(rmt_enable(tx),"TX enable"))return fail("ALLOC_TX");
   txEnabled=true;ch=int(GPIO.func_out_sel_cfg[pins[i]].func_sel)-RMT_SIG_OUT0_IDX;
   if(ch<0||ch>=4||RMT.chnconf0[ch].mem_size_chn!=1||RMT.chnconf0[ch].dma_access_en_chn)return fail("TX_CHANNEL");
   mask=RMT_LL_EVENT_TX_MASK(ch)|RMT_LL_EVENT_TX_ERROR(ch);rmt_ll_enable_interrupt(&RMT,mask,false);
   pcnt_unit_config_t uc{};uc.low_limit=-32767;uc.high_limit=32767;uc.flags.accum_count=true;
   pcnt_chan_config_t cc{};cc.edge_gpio_num=pins[i];cc.level_gpio_num=-1;cc.flags.io_loop_back=true;
   if(!ok(pcnt_new_unit(&uc,&pc),"PCNT unit")||!ok(pcnt_new_channel(pc,&cc,&edge),"PCNT channel")||
      !ok(pcnt_channel_set_edge_action(edge,PCNT_CHANNEL_EDGE_ACTION_HOLD,PCNT_CHANNEL_EDGE_ACTION_INCREASE),"PCNT edge")||
      !ok(pcnt_unit_add_watch_point(pc,32767),"PCNT high")||
      !ok(pcnt_unit_add_watch_point(pc,-32767),"PCNT low")||!ok(pcnt_unit_enable(pc),"PCNT enable"))return fail("ALLOC_PCNT");
   pcEnabled=true;
   if(!ok(pcnt_unit_clear_count(pc),"PCNT clear")||!ok(pcnt_unit_start(pc),"PCNT start"))return fail("PCNT_START");
   // Idle high from the start, as every move expects.
   RMT.chnconf0[ch].idle_out_en_chn=1;RMT.chnconf0[ch].idle_out_lv_chn=1;RMT.chnconf0[ch].conf_update_chn=1;fence();
   pcStarted=true;return true;
 }
 bool attached()const{return pcStarted;}
 // Start a new move's ledger on the same hardware. Safe while another axis runs.
 IRAM_ATTR bool rearm(const Spec& spec){
   if(!pcStarted||running||failed)return fail("REARM");
   const Axis old=*this;
   *this=Axis{};
   i=old.i;ch=old.ch;mask=old.mask;tx=old.tx;pc=old.pc;edge=old.edge;
   txEnabled=pcEnabled=pcStarted=true;inputReg=old.inputReg;inputMask=old.inputMask;
   s=&spec;
   if(!s->clock||s->clock%1000000)return fail("CLOCK_NOT_INTEGER_MHZ");
   ticksPerUs=s->clock/1000000;
   lowTicks=s->low;
   if(!lowTicks||lowTicks>32767||uint64_t(s->horizon)*ticksPerUs>UINT32_MAX-maxLoop)
     return fail("CLOCK_RANGE");
   horizonTicks=s->horizon*ticksPerUs;
   trackingMaxPeriod=min(lowTicks+32767,horizonTicks);
   if(pcnt_unit_clear_count(pc)!=ESP_OK||readCounter()!=0)return fail("REARM_COUNT");
   if(!high())return fail("REARM_LEVEL");
   return true;
 }
IRAM_ATTR bool putPeriod(uint32_t pp){
   uint32_t low=lowTicks;
   if(pp<=low||pp-low>32767||low>32767)return fail("PERIOD_RANGE");
   rmt_symbol_word_t word{};word.level0=0;word.duration0=low;word.level1=1;word.duration1=pp-low;
   RMTMEM[ch][0]=word.val;fence();return true;
 }
 IRAM_ATTR void rateStats(uint32_t pp){
   uint32_t hz=(s->clock+pp/2)/pp;minRate=min(minRate,hz);maxRate=max(maxRate,hz);
 }
 // Observe exact PCNT count, reject any regression or extra edge. Separate
 // from register max-loop count (which is NOT live emitted count).
 IRAM_ATTR bool observe(){
   int64_t prev=sampleBefore;
   sampleBefore=esp_timer_get_time();
   int v=readCounter();const int64_t now=esp_timer_get_time();
   sampleAfter=now;++samples;
   if(v<0||uint32_t(v)<total){v=readCounter();sampleAfter=esp_timer_get_time();if(v<0||uint32_t(v)<total)return fail("PCNT_REGRESSION");}
   if(uint32_t(v)>lookaheadEnd()||uint32_t(v)>target())return fail("COUNT_EXCESS");
   if(uint32_t(v)!=total){
     // The first new step cannot precede the previous sample, and the rest
     // follow at least one period apart, so after a long gap the latest step
     // is recent. Still the earliest possible time, rounded down.
     const uint32_t later=uint32_t(v)-total-1;
     edgeEarliest=hadSample?min(sampleBefore,prev+int64_t(later*min(p,priorP)/ticksPerUs)):firstStart;
     edgeDetected=now;
     total=uint32_t(v);
   }
   pcReadBefore=sampleBefore;pcReadAfter=sampleAfter;observedTotal=total;
   lastSample=sampleAfter;hadSample=true;freshObservation=true;
   const uint32_t raw=RMT.int_raw.val;
   if(raw&RMT_LL_EVENT_TX_ERROR(ch))return fail("RMT_ERROR",raw);
   return true;
 }
 // Renew the finite grant without stopping: one register write sets the
 // limit and zeroes the loop counter, and the update bit latches the limit.
 // Caller holds commitMux and has established the pulse phase.
 IRAM_ATTR void resetGrant(uint32_t grant){
   rmt_chn_tx_lim_reg_t word{};
   word.val=RMT.chn_tx_lim[ch].val;
   word.tx_loop_num_chn=grant;word.loop_count_reset_chn=1;
   RMT.chn_tx_lim[ch].val=word.val;
   RMT.chnconf0[ch].conf_update_chn=1;fence();
 }
 // Reset at once, whatever part of the step this is, then prove which steps
 // the new grant covers. The loop counter advances at the end of the low
 // pulse (measured 2026-12-21), so completed steps are `count` while high and
 // `count-1` while low. If an edge may have fallen across the write, reset
 // again; every attempt only renews the same finite grant.
 IRAM_ATTR bool renewByReset(uint32_t grant,int& current){
   for(unsigned attempt=0;attempt<4;++attempt){
     const int before=high();
     const int count=readCounter();
     const int level=high();
     if(count<1||level!=before){++resetRetries;continue;}
     resetGrant(grant);
     const int after=high();
     const int countAfter=readCounter();
     // High: a following low pulse has not finished the next step yet.
     // Low: still low with no new pulse, so the one in progress had not finished.
     const bool proven=level?(countAfter==count||(!after&&countAfter==count+1)):(!after&&countAfter==count);
     if(proven){
       current=count;base=uint32_t(level?count:count-1);limit=hwLimit=grant;
       return true;
     }
     ++resetRetries;
   }
   return false;
 }
 // A fresh finite hardware epoch. Counter reset is only allowed when
 // prior epoch reached its independently verified terminal count.
 // A single-step grant serves speeds below the safe start rate.
 // It is a short pulse; the caller spaces them.
 static constexpr uint32_t singleRate=20000;
 IRAM_ATTR bool start(int64_t now,bool fresh,bool single=false){
   if(running||total>=target()||readCounter()!=int(total))return fail("START_LEDGER");
   uint32_t newP=single?period(singleRate,s->clock):fresh?period(s->startRate[i],s->clock):p;
   if(!newP)return fail("START_PERIOD");
   const uint32_t capacity=permitted(newP);
   if(!capacity)return fail("HORIZON_TOO_SHORT");
   const uint32_t nextLimit=min(single?1U:maxLoop,min(target()-total,capacity));
   if(!nextLimit)return fail("ZERO_LIMIT");
   // Restore v5b's full finite-epoch initialization for all starts.
   // Natural restarts are still reached only after exact terminal proof.
   rmt_ll_clear_interrupt_status(&RMT,mask);
   rmt_ll_tx_enable_wrap(&RMT,ch,false);
   rmt_ll_tx_enable_loop(&RMT,ch,true);
   rmt_ll_tx_enable_loop_count(&RMT,ch,true);
   rmt_ll_tx_enable_loop_autostop(&RMT,ch,true);
   rmt_ll_tx_enable_carrier_modulation(&RMT,ch,false);
   rmt_ll_tx_reset_pointer(&RMT,ch);
   RMT.chnconf0[ch].idle_out_en_chn=1;RMT.chnconf0[ch].idle_out_lv_chn=1;
   for(unsigned j=1;j<48;++j)RMTMEM[ch][j]=eof;
   if(!putPeriod(newP))return false;
   rmt_ll_tx_set_loop_count(&RMT,ch,nextLimit);
   rmt_ll_tx_reset_loop_count(&RMT,ch);
   base=total;limit=hwLimit=nextLimit;
   p=priorP=newP;lastEditUs=0;
   // Preserve a pending rate request across maximum-loop rollover.
   if(fresh){if(requestAt)++superseded;requestedPeriod=newP;requestAt=0;}
   int64_t at=esp_timer_get_time();
   if(!rateAppliedAt||fresh)rateAppliedAt=at;
   if(fresh){
     trackingGoal=trackingNext=p;trackingDue=at;
   }
   if(starts==0)firstStart=at;
   else maxTerminalDelay=max(maxTerminalDelay,elapsed(at,lastEnd));
   lastSample=sampleBefore=sampleAfter=edgeEarliest=edgeDetected=at;hadSample=true;freshObservation=false;
   rmt_ll_tx_start(&RMT,ch);
   lastRefillAt=at;
   running=true;++starts;rateStats(p);maxAhead=max(maxAhead,limit);
   maxEpoch=max(maxEpoch,limit);
   maxEndAhead=max(maxEndAhead,ceilTicksUs(limit*p));
   if(fresh&&starts>1)firstRestartPeriod=newP;
   return true;
 }
 // Natural loop completion only. Return to idle with an exact ledger;
 // it is never legal to reset a counter mid-run to hide an underrun.
 IRAM_ATTR bool finishIfEnded(){
   if(!running)return true;
   if(!observe())return false;
   const uint32_t raw=RMT.int_raw.val;
   if(!(raw&(RMT_LL_EVENT_TX_DONE(ch)|RMT_LL_EVENT_TX_LOOP_END(ch))))return true;
   if(!high())return true;
   if(!observe())return false;
   if(total!=lookaheadEnd())return fail("TERMINAL_MISMATCH",raw);
   running=false;terminalCount=total;lastEnd=esp_timer_get_time();
   return true;
 }
 IRAM_ATTR int64_t guardLead(int64_t now)const{
   // Minimum time until old terminal based on prior sample's timestamp,
   // using the shorter old/new period. The guard is a test hypothesis.
   uint32_t left=lookaheadEnd()-total;
   uint32_t ticks=(left+(total>base?1:0))*min(p,priorP);
   return int64_t(ticks/ticksPerUs)-elapsed(now,edgeEarliest);
 }
 // Scheduling only; the original independently checked hard guard
 // still controls publication. An epoch/target with no possible count
 // renewal never displaces an axis which can renew.
 IRAM_ATTR int64_t refillOrderLead(int64_t now)const{
   if(!running||limit==maxLoop||lookaheadEnd()==target()||done())return INT64_MAX;
   return guardLead(now);
 }
 IRAM_ATTR bool service(int64_t now,int64_t wakeAt){
   if(!running)return true;
   // Renewing takes most of the worker's time, and with three axes there would be too little left for
   // loop(). So only when it is needed, or when the speed changes.
   if(freshObservation&&sampleAfter>=wakeAt&&requestedPeriod==p&&(trackingNext==p||now<trackingDue)&&
      guardLead(now)>=plentyUs){
     ++refillSkipped;return true;
   }
   // The worker has independently observed both axes earlier on THIS
   // wake, before any count renewal. Reuse only a genuinely fresh
   // measured count/bracket, younger than one shortest pulse and one
   // worker interval, with ample conservative remaining guard lead.
   // If late or near the deadline, use v8's separate service observation
   // to tighten the edge bracket. No change to the actual final guard.
   const uint32_t age=elapsed(now,sampleBefore);
   const uint32_t periodUs=min(p,priorP)/ticksPerUs;
   if(freshObservation&&sampleAfter>=wakeAt&&age<min(wakeUs,periodUs)&&
      guardLead(now)>=guardUs+wakeUs){
     ++serviceReuse;maxReuseAgeUs=max(maxReuseAgeUs,age);
   }else{
     ++serviceRefresh;if(!observe())return false;
   }
   if(done())return true;
   // Retain the preceding period conservatively for two possible
   // in-flight/prefetched cycles after a register edit.
   if(lastEditUs&&now-lastEditUs>=2*int64_t(ceilTicksUs(max(p,priorP))))
     priorP=p;
   if(trackingNext!=p&&now>=trackingDue){
     if(trackingNext<=lowTicks||trackingNext>trackingMaxPeriod)return fail("TRACK_GOAL_RANGE");
     request(trackingNext,trackingDue);
   }
   if(requestedPeriod<=lowTicks||requestedPeriod-lowTicks>32767)return fail("PERIOD_RANGE");
   if(requestedPeriod!=p&&(requestedPeriod!=trackingNext||now<trackingDue))
     return fail("TRACK_SLEW_EARLY");
   uint32_t pending=lookaheadEnd()-total,newP=p;
   // A slowdown may make the previously authorized tail too long. Defer
   // the rate edit until remaining authorized count fits the OLD horizon.
   if(requestedPeriod!=p){
     const uint32_t fit=permitted(max(requestedPeriod,max(p,priorP)));
     if(pending<=fit)newP=requestedPeriod;else ++rateDeferred;
   }
   // Authorize a conservative whole-number count, based on the longer
   // old/new period if editing. No pulse reserve beyond the time horizon.
   // A genuine slower request must cap authorization even while it
   // is deferred, otherwise the previous fast tail can never drain.
   uint32_t budgetP=max(max(p,priorP),requestedPeriod);
   const uint32_t cap=permitted(budgetP);
   if(!cap)return fail("HORIZON_TOO_SHORT");
   const uint32_t want=min(maxLoop,min(target()-base,(total-base)+cap));
   uint32_t next=max(limit,want);
   const bool editRate=newP!=p,editCount=next!=limit;
   // Restore v2 immediate refill cadence; keep slower-request budget fix.
   if(!editRate&&!editCount)return true;
   // Rate-only edits may wait a wake; count renewal must not wait.
   // A conservative preflight margin avoids entering a critical commit
   // when there is no count work and the old terminal is close.
   if(editRate&&!editCount){
     const int64_t lead=guardLead(esp_timer_get_time());
     if(lead<guardUs+wakeUs){
       ++optionalRateDeferrals;minOptionalLead=min(minOptionalLead,uint32_t(max(int64_t(0),lead)));
       return true;
     }
   }
   // No edits after terminal; deadline errors are measured, not retried.
   const uint32_t oldPeriod=p;
   const int64_t oldRateAppliedAt=rateAppliedAt;
   const int64_t before=esp_timer_get_time();
   portENTER_CRITICAL(&commitMux);
   int current=readCounter();++commitReads;
   const uint32_t plannedEnd=base+next;
   // For an already requested renewal, anchor the same finite cap to
   // the fresh independent commit count (never a prediction). This
   // avoids losing the authorization horizon to observation reuse.
   // Do not turn a rate-only edit into a count edit or exceed target,
   // maxLoop, or the conservative longer-period cap.
   if(editCount&&current>=int(total)&&current<=int(lookaheadEnd()))
     next=max(limit,min(maxLoop,min(target()-base,(uint32_t(current)-base)+cap)));
   int64_t at=esp_timer_get_time();
   int64_t lead=guardLead(at);
   bool ready=current>=int(total)&&current<=int(lookaheadEnd())&&!done()&&!err()&&lead>=guardUs;
   // The readiness check still uses the earlier observed count and
   // conservative edge bracket, not a later presumed edge timestamp.
   if(ready){
     if(editRate){
       // Only check and publish register/ledger state under the mux.
       // Diagnostics and floating-point slew measurements below do not
       // need to delay other interrupts.
       putPeriod(newP);priorP=p;p=newP;lastEditUs=at;
     }
     if(editCount){
       // Never let either the old or the new register value reach past the
       // target. Near it, extend the existing grant instead, which
       // gives an exact final stop.
       if(uint32_t(current)+1+max(hwLimit,cap)<=target()){
         if(renewByReset(cap,current))++resets;
         else fail("RESET_PHASE");
       }else{
         rmt_ll_tx_set_loop_count(&RMT,ch,next);
         RMT.chnconf0[ch].conf_update_chn=1;fence();
         limit=hwLimit=next;++resetDeferred;
       }
       if(uint32_t(current)>total){edgeEarliest=sampleBefore;edgeDetected=at;total=uint32_t(current);}
     }
   }
   portEXIT_CRITICAL(&commitMux);
   if(failed)return false;
   const int64_t finished=esp_timer_get_time();
   uint32_t work=elapsed(finished,before);maxCommitUs=max(maxCommitUs,work);commitUs+=work;
   // Count extensions separately from rate-only edits. No new reads,
   // timer calls or diagnostics inside the register critical section.
   if(editCount){
     ++refillAttempts;
     const uint32_t boundedLead=uint32_t(max(int64_t(0),lead));
     if(boundedLead<minRefillLead){minRefillLead=boundedLead;minRefillAt=total;}
     maxWakeToRefillUs=max(maxWakeToRefillUs,elapsed(finished,wakeAt));
     if(ready){
       minAcceptedRefillLead=min(minAcceptedRefillLead,boundedLead);
       maxRefillGapUs=max(maxRefillGapUs,elapsed(finished,lastRefillAt));
       lastRefillAt=finished;
     }else ++refillRefusals;
   }
   if(!ready){
     ++guardRefusals;if(!editCount)++rateOnlyRefusals;refusedLead=min(refusedLead,uint32_t(max(int64_t(0),lead)));
     if(current<0||current>int(lookaheadEnd()))return fail("COMMIT_READ");
     return true;
   }
   if(editRate){
     {
       const float dt=float(max(int64_t(1),at-oldRateAppliedAt))*1.e-6f;
       const float slew=std::abs(float(s->clock)/float(newP)-float(s->clock)/float(oldPeriod))/dt;
       maxAppliedSlew=max(maxAppliedSlew,slew);
       if(slew>float(slewLimit(oldPeriod,newP))+2.f)++accelViolations;
     }
     ++rateWrites;rateStats(p);markApplied(at);
     if(!planTrackingStep(at))return false;
   }
   if(editCount){++extensions;commitExtraPulses+=lookaheadEnd()>plannedEnd?lookaheadEnd()-plannedEnd:0;maxEpoch=max(maxEpoch,limit);}
   const uint32_t ahead=lookaheadEnd()-uint32_t(current);
   maxAhead=max(maxAhead,ahead);
   // Conservative edge bound at the commit; old current pulse can be
   // longer than the new period by one interval. Track excess explicitly.
   const uint32_t ep=max(p,priorP);
   const uint32_t endBound=ceilTicksUs(ahead*ep);
   maxEndAhead=max(maxEndAhead,endBound);
   if(endBound>s->horizon)maxEdgeExcess=max(maxEdgeExcess,endBound-s->horizon);
   if(uint32_t(current)>target())return fail("TARGET_EXCESS");
   return true;
 }
 IRAM_ATTR bool shorten(){
   // Withdrawal: no new pulse authorization. Decrease max loop count
   // only if the old remaining count allows a three-edge lead. If too
   // late, leave the old finite boundary in place (still within lease).
   if(!running)return true;
   if(!observe())return false;
   withdrawPrior=lookaheadEnd();withdrawAt=total;
   portENTER_CRITICAL(&commitMux);
   int c=readCounter();
   bool good=c>=int(total)&&c<=int(lookaheadEnd());
   if(good&&!done()){
     uint32_t next=min(limit,uint32_t(c)-base+3);
     if(next<limit){
       rmt_ll_tx_set_loop_count(&RMT,ch,next);RMT.chnconf0[ch].conf_update_chn=1;fence();
       limit=hwLimit=next;++shortens;
     }
   }
   portEXIT_CRITICAL(&commitMux);
   withdrawLimit=lookaheadEnd();
   if(!good)return fail("WITHDRAW_READ");
   return true;
 }
};
