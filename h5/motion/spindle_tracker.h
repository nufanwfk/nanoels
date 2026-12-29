#pragma once
#include "capture_owner.h"
// Worker-side view of the spindle. Included only by the motion worker, inside an
// unnamed namespace, so its code can live in internal memory.
//
// At low speed every encoder edge is timed by an interrupt. That is too many
// interrupts at high speed, where the hardware count is read at regular times
// instead. Both feed one line fit, so the speed can change between the two in a move.
struct SpindleHistory {
 static constexpr unsigned size=24,least=12;
 // Counts are doubled. A timed edge is exactly at a count. A count that was read is
 // on average half a count further.
 els_rmt_phase::Sample data[size]{};unsigned n=0;
 __attribute__((always_inline)) const els_rmt_phase::Sample* begin()const{return data;}
 __attribute__((always_inline)) const els_rmt_phase::Sample* end()const{return data+n;}
 __attribute__((always_inline)) const els_rmt_phase::Sample& front()const{return data[0];}
 __attribute__((always_inline)) const els_rmt_phase::Sample& back()const{return data[n-1];}
 // The last 5 ms. At low speed at least 12 edges, up to 2 s.
 IRAM_ATTR void push(int64_t tick,int64_t halfCounts){
   unsigned first=0;
   while(first<n&&(n-first>=size||data[first].time<tick-20000000||
         (data[first].time<tick-50000&&n-first>=least)))++first;
   if(first){for(unsigned i=first;i<n;++i)data[i-first]=data[i];n-=first;}
   data[n++]={tick,double(halfCounts),0.};
 }
};

// Smooth position, speed and acceleration of the spindle, from one count to the next.
// Gears and edges are never quite even. Following every bit of that asks more of an axis
// than it can do, and then it hunts around the line. This gives less weight to older
// counts, over `memory`, and doesn't lag while the speed changes steadily.
struct SpindleFilter {
 static constexpr float memory=.012f; // seconds
 bool on=false;
 int64_t time=0;             // of the latest count
 int32_t base=0;             // the latest count
 float ahead=0,rate=0,accel=0; // position beyond `base`, counts/s and counts/s^2
 IRAM_ATTR void start(int64_t at,int32_t count,float beyond,float speed){
   on=true;time=at;base=count;ahead=beyond;rate=speed;accel=0;
 }
 IRAM_ATTR void add(int64_t at,int32_t count,float beyond){
   const float dt=float(at-time)*1.e-7f,moved=float(count-base);
   if(!(dt>0))return;
   time=at;base=count;
   // Too slow for smoothing. Also the first count after standing still.
   if(dt>memory){rate=moved/dt;accel=0;ahead=beyond;return;}
   const float x=dt/memory,keep=1.f/(1.f+x*(1.f+x*(.5f+x*(1.f/6.f)))),drop=1.f-keep;
   const float expected=ahead+dt*(rate+.5f*accel*dt),error=moved+beyond-expected;
   ahead=expected+(1.f-keep*keep*keep)*error-moved;
   rate+=accel*dt+1.5f*drop*drop*(1.f+keep)/dt*error;
   accel+=drop*drop*drop/(dt*dt)*error;
 }
};

struct SpindleTracker {
 static constexpr int64_t readEvery10=2000; // 200 us between readings at high speed
 static constexpr uint32_t minEdgeUs=1000000/maxEdgeRate;
 static constexpr uint32_t settleUs=10;      // spikes are over by then
 static constexpr int turnedCounts=3;       // this many counts back is really turning back
 // All below is for a spindle that turns forwards. When it turns backwards, counts are
 // mirrored on the way in, and positions and speeds on the way out. Count n covers the angles
 // from n to n+1, so its mirror image is -(n+1), which is ~n.
 bool backwards=false;
 IRAM_ATTR int32_t facing(int32_t count)const{return backwards?~count:count;}
 CaptureOwner& source;
 SpindleHistory history;   // only to start the filter
 SpindleFilter filter;
 els_rmt_phase::Sample model{};
 double modelAccel=0;
 int32_t lastCount=0;      // latest known hardware count
 int64_t lastSeen10=0;     // when it was read, or when its edge was
 int64_t lastMoved10=0;    // when it last changed
 // Edges are being timed, or still reading until the first one after high speed.
 bool timed=false,reading=false;
 bool have=false,ready=false,dirty=false;
 uint32_t noise=0,late=0,missed=0; // edges left out, for diagnosis
 const char* fault=nullptr;
 int64_t cleanSince=0;
 int64_t aheadSince=0;     // when the hardware count got ahead of the edges
 explicit SpindleTracker(CaptureOwner& owner):source(owner){}
 IRAM_ATTR bool fail(const char* reason){if(!fault)fault=reason;return false;}
 // Forget all readings and start again. Only while nothing follows the spindle.
 void recover(){
   CaptureEvent e;while(source.pop(e)){}
   source.drops.store(0);source.readErrors.store(0);
   fault=nullptr;backwards=false;history.n=0;filter.on=false;aheadSince=0;have=timed=reading=ready=dirty=false;model={};
   cleanSince=esp_timer_get_time();
 }
 // Enough clean, recent readings to launch from.
 bool steady(){
   return !fault&&!backwards&&have&&filter.on&&esp_timer_get_time()-cleanSince>=50000&&
     fit()&&model.rate>(timed?0:maxEdgeRate/2)&&!overdue(esp_timer_get_time()*10);
 }
 // Enough to go on along a line that is known already.
 bool usable()const{return !fault&&have&&ready;}
 // How long it is known not to have reached the next count. An edge would show at
 // once, a count only when it is read.
 IRAM_ATTR int64_t still(int64_t at10)const{return (timed?at10:lastSeen10)-lastMoved10;}
 // No new count for twice as long as expected, and at least 750 us.
 IRAM_ATTR bool overdue(int64_t at10)const{
   const int64_t gap=still(at10);
   return gap>7500&&!(double(gap)*model.rate<2.*els_rmt_phase::ticksPerSecond);
 }
 // It turns the other way now. Start again with the mirror image.
 IRAM_ATTR void turned(){
   backwards=!backwards;lastCount=~lastCount;
   history.n=0;filter.on=false;aheadSince=0;
   model={lastSeen10,double(lastCount),0.};modelAccel=0;
 }
 IRAM_ATTR void add(int64_t at10,int32_t count,bool edge){
   if(!have||count!=lastCount)lastMoved10=at10;
   have=true;lastCount=count;lastSeen10=at10;
   dirty=true;
   if(filter.on){filter.add(at10,count,edge?0.f:.5f);return;}
   history.push(at10,2*int64_t(count)+(edge?0:1));
   if(history.n<SpindleHistory::least||!fit())return;
   filter.start(at10,count,float(model.count-count),float(model.rate));
 }
 // `actual` is the hardware count at `now`, which edges up to then can't be beyond.
 IRAM_ATTR bool consume(int64_t now,int32_t actual,bool fast){
   CaptureEvent e;
   for(unsigned j=0;j<CaptureOwner::ringSize&&source.pop(e,uint32_t(now)-settleUs);++j){
     const int64_t at=source.tickToCpu10(e.ticks,e.callbackUs,now);
     // A spike on the wire moves the count for a moment.
     int32_t count=facing(e.count);
     // Behind the last one it can be that the spindle has turned around.
     if(count>facing(actual)&&(!have||count>lastCount)){++noise;continue;}
     if(!timed){
       // Edges from before the latest reading are no news.
       if(have&&(at<=lastSeen10||(count<=lastCount&&count>lastCount-turnedCounts)))continue;
       timed=true;reading=false;
       if(!have)lastCount=count-1;
     }
     if(fast&&int32_t(uint32_t(now)-e.callbackUs)>750)return fail("CAPTURE_BACKLOG");
     const int32_t age=int32_t(e.callbackUs-uint32_t(at/10));
     if(age< -int32_t(source.calUncertaintyUs)||
        uint32_t(std::max(int32_t(0),age))+source.calUncertaintyUs>=minEdgeUs){
       ++late;continue; // The count may be from after the next edge.
     }
     // A real encoder bounces: extra edges without a new count, or a step back and
     // forth. Only a count beyond the last one is news.
     const int64_t delta=int64_t(count)-lastCount;
     if(have&&(at<=lastSeen10||(delta<=0&&delta>-turnedCounts))){++noise;continue;}
     if(delta<0){turned();count=facing(e.count);}
     add(at,count,true);
   }
   if(source.drops.load(std::memory_order_relaxed)||source.readErrors.load(std::memory_order_relaxed))return fail("CAPTURE_QUEUE");
   return true;
 }
 // On every wake. `edges` tells whether edges are being timed. `fast` means an axis
 // follows at more than the speed it can stop from at once, so readings must be in order.
 IRAM_ATTR bool observe(int64_t now,bool edges,bool fast){
   if(fault)return false;
   // No edge since the start: it stands still. Read where, instead of waiting for one.
   if(!have&&now-cleanSince>20000)reading=true;
   if(!edges){CaptureEvent e;while(source.pop(e)){}timed=false;reading=true;}
   const int64_t before=esp_timer_get_time();
   int32_t actual=0;
   if(!source.read(actual))return fail("COUNT_READ");
   const int64_t after=esp_timer_get_time();
   if(edges&&!consume(before,actual,fast))return false;
   if(edges&&timed){
     // An edge that just came in isn't used yet. If the count stays ahead, one was left out.
     const int64_t ahead=int64_t(facing(actual))-lastCount;
     if(ahead<=0)aheadSince=0;
     else if(!aheadSince)aheadSince=after;
     else if(after-aheadSince>=(ahead>1?50:150)&&(before+after)*5>lastSeen10){
       ++missed;aheadSince=0;add((before+after)*5,facing(actual),false);
     }
   }else if(reading&&after-before<=4&&(!have||(before+after)*5-lastSeen10>=readEvery10)){
     if(have&&facing(actual)<=lastCount-turnedCounts)turned();
     if(!have||facing(actual)>=lastCount)add((before+after)*5,facing(actual),false);
   }
   // If it stops, the next count is late, and rate() falls. The axis slows down with it.
   return true;
 }
 IRAM_ATTR bool fit(){
   if(fault||!history.n)return false;
   if(dirty||!ready){
     modelAccel=filter.on?filter.accel:0.;
     if(filter.on)model={filter.time,double(filter.base)+filter.ahead,filter.rate>0?filter.rate:0.};
     else if(history.n<2)model={history.back().time,history.back().count*.5,0.};
     else{
       model=els_rmt_phase::fit(history,history.back().time,2*model.rate);
       model.count*=.5;model.rate*=.5;
       if(model.rate<0)model.rate=0;
     }
     dirty=false;ready=true;
   }
   return std::isfinite(model.rate);
 }
 // For the outside: signed, and negative while it turns backwards.
 IRAM_ATTR double position(int64_t at10)const{return backwards?-predict(at10):predict(at10);}
 IRAM_ATTR double velocity(int64_t at10)const{return backwards?-rate(at10):rate(at10);}
 IRAM_ATTR double acceleration(int64_t at10)const{return backwards?-accel(at10):accel(at10);}
 // Counts per second. If the next count is late, the spindle has slowed down.
 IRAM_ATTR double rate(int64_t at10)const{
   const double gap=double(still(at10));
   if(model.rate*gap<=1.5*els_rmt_phase::ticksPerSecond)return std::max(0.,model.rate+accel(at10)*double(at10-model.time)/els_rmt_phase::ticksPerSecond);
   return els_rmt_phase::ticksPerSecond/gap;
 }
 // Counts per second squared, 0 if the next count is late.
 IRAM_ATTR double accel(int64_t at10)const{
   return model.rate*double(still(at10))<=1.5*els_rmt_phase::ticksPerSecond?modelAccel:0.;
 }
 // Not beyond the next count, as long as that hasn't come.
 IRAM_ATTR double predict(int64_t at10)const{
   const double dt=double(at10-model.time)/els_rmt_phase::ticksPerSecond;
   const double count=model.count+dt*(model.rate+.5*accel(at10)*dt);
   double limit=double(lastCount)+1.5;
   if(!timed)limit+=model.rate*double(at10-lastSeen10)/els_rmt_phase::ticksPerSecond;
   return count<limit?count:limit;
 }
};
