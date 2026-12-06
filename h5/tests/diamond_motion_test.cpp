// Host adapter. run_diamond_tests.py inserts the ACTUAL firmware functions.
#include "diamond.h"
#include <algorithm>
#include <cassert>
#include <climits>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
using std::min; using std::max;
struct String : std::string {
  String() {} String(const char* p):std::string(p) {} String(const std::string& p):std::string(p) {}
  String(int v):std::string(std::to_string(v)) {}
};
String operator+(const char* a,const String& b) { return String(std::string(a)+b); }
#define IRAM_ATTR
#define pdTRUE true
#define DLOW(pin) ((void)(pin))
#define DHIGH(pin) ((void)(pin))
bool xSemaphoreTake(int,int) { return true; }
void xSemaphoreGive(int) {}
uint64_t nowUs;
unsigned long micros() { return nowUs; }
struct Axis {
  bool movingManually=false, continuous=false, direction=false, directionInitialized=false;
  long pos=0,motorPos=0,posGlobal=0,pendingPos=0;
  long leftStop=4000,rightStop=0,backlashSteps=100;
  long speedStart=1000,speedManualMove=10000,acceleration=50000,decelerateSteps=100;
  long motorSteps=800,screwPitch=20000;
  double speed=1000; long speedMax=10000;
  unsigned long stepStartUs=0;
  int mutex=0,step=0;
} z,x;
void setDir(Axis* a,bool dir) {
  if (a->direction!=dir || !a->directionInitialized) {
    a->speed=a->speedStart;a->direction=dir;a->directionInitialized=true;
  }
}
bool isOn=true,auxForward=true,beepFlag=false,opIndexAdvanceFlag=false;
bool motorOverTemperature=false,thermalStopPending=false,thermalSavePending=false;
float spindleRpmLimit() { return 1000000; }
const int ENCODER_STEPS_INT=4400;
const long LCD_HASH_INITIAL=-123;
long lcdHashLine3;
int rpm=30,starts=1,turnPasses=2,opDuprSign=1;
long dupr=20000,opDupr=20000,opIndex=0;
float coneRatio=0;
int measure=0;
const int MEASURE_METRIC=0;
long diamondLeadInDu=10000,diamondLeadOutDu=10000;
int diamondIntendedRpm=30;
String diamondMessage;
int diamondState=0,diamondPhaseZero=0;
int64_t diamondTicks=0,diamondLegTick=0;
bool diamondReturning=false,diamondRampIn=true;
long diamondLegStart=0,diamondTaperOrigin=0;
double diamondReversePhaseOffsetDegrees=0;
long spindlePosGlobal=0;
bool isThreadingMode() { return true; }
int getApproxRpm() { return rpm; }
int spindleModulo(long v) { return (v%ENCODER_STEPS_INT+ENCODER_STEPS_INT)%ENCODER_STEPS_INT; }
void setIsOnFromLoop(bool on) { isOn=on; if (!on) z.pendingPos=x.pendingPos=0; }
void beep() { beepFlag=true; }
// FIRMWARE_FUNCTIONS

void tick() {
  nowUs+=20;
  diamondTicks=int64_t(nowUs*double(rpm)*ENCODER_STEPS_INT/60000000);
  spindlePosGlobal=diamondTicks%ENCODER_STEPS_INT;
  modeDiamond();moveAxis(&z);moveAxis(&x);
}
void prepare(int count,int sign,bool external) {
  z=Axis();x=Axis();x.leftStop=200;x.backlashSteps=20;
  starts=count;turnPasses=2;dupr=opDupr=sign*20000L;opDuprSign=sign;
  auxForward=external;isOn=true;opIndex=0;opIndexAdvanceFlag=false;
  diamondState=0;diamondReturning=false;diamondTicks=0;nowUs=0;spindlePosGlobal=0;
  diamondMessage="";coneRatio=0;measure=MEASURE_METRIC;
  diamondLeadInDu=diamondLeadOutDu=10000;
  rpm=max(1,int(diamondEndMaxRpm()*.5));diamondIntendedRpm=rpm;
}
int main() {
  // Depth and skip semantics are exactly the pre-refactor normal-thread formula.
  for (int n : {1,3,9}) for (int count : {1,3,10}) {
    starts=n;turnPasses=count;
    for (opIndex=1;opIndex<=count*n;opIndex++) {
      float fraction=(count-ceil(opIndex/float(n)))/count;fraction*=fraction;
      assert(threadPassDepth(0,200,n)==long(200-200*fraction));
      assert(threadPassDepth(200,0,n)==long(200*fraction));
    }
    opIndex=1;opIndexAdvanceFlag=true;advanceThreadPassIfRequested(n);
    assert(opIndex==(1+n<count*n ? 1+n : 1));
  }
  // Both hands, all starts, same X depth per full depth level; endpoint
  // take-up never moves the carriage outside its stops, with nonzero backlash.
  for (int n : {1,3,9}) for (int sign : {-1,1}) for (bool ext : {false,true}) {
    prepare(n,sign,ext);
    int legs=0;std::vector<int> anchors;
    for (int i=0;isOn && i<100000000;i++) {
      int oldState=diamondState;
      long before=opIndex,cutX=x.pos;
      tick();
      assert(z.pos>=0 && z.pos<=4000 && x.pos>=0 && x.pos<=200);
      if (oldState==4 && diamondState!=4) legs++;
      if (oldState==4) assert(x.pos==cutX); // no retract or unsolicited infeed
      if (diamondState==4 && oldState!=4) {
        int phase=spindleModulo(diamondLegTick);
        if (opIndex<=n) anchors.push_back(phase);
        else assert(phase==anchors.at(legs%(2*n)));
      }
      if (opIndex!=before && before>0 && opIndex<=turnPasses*n) {
        if ((opIndex-1)%n==0) assert(legs%(2*n)==0);
      }
    }
    assert(!isOn && legs==4*n);
    assert(z.pos==(sign>0?0:4000));assert(x.pos==(ext?0:200));
  }
  // Enter immediately changes the shared X target while a leg is in progress.
  for (bool returning : {false,true}) {
    prepare(3,1,true);turnPasses=5;
    while (!(diamondState==4 && diamondReturning==returning && z.pos>1000 && z.pos<3000)) tick();
    long oldX=x.pos,oldIndex=opIndex;
    opIndexAdvanceFlag=true;modeDiamond();
    assert(opIndex==oldIndex+starts && x.pendingPos>0 && x.pos==oldX);
    for(int i=0;i<10000 && x.pos==oldX;i++)tick();
    assert(x.pos>oldX && isOn);
  }
  // Same taper target in either direction at the same axial position.
  prepare(3,1,true);coneRatio=.1f;
  feedThreadPass(&z,&x,1000,150,0);long expected=x.pendingPos;
  assert(expected==100); // 150 - .1/2 * 1000
  takeUpThreadBacklash(&z,-1);
  feedThreadPass(&z,&x,1000,150,0);assert(x.pendingPos==expected);
  // A tapered pass uses normal threading's X-limit completion. Its changing
  // length must not change the reverse hand's phase on the overlapping helix.
  prepare(1,1,true);coneRatio=.1f;
  std::vector<int> reverseHelixPhases;
  int taperLegs=0;
  for (int i=0;isOn && i<100000000;i++) {
    int previous=diamondState;bool reverse=diamondReturning;
    tick();
    if (previous==4 && diamondState!=4) taperLegs++;
    if (diamondState==4 && previous!=4 && diamondReturning) {
      double lead=fabs(double(dupr))*starts*z.motorSteps/z.screwPitch;
      double in=double(diamondLeadOutDu)*z.motorSteps/z.screwPitch;
      long ticksAtReference=diamondLegTick+lround((diamondLegStart-1000+in)*ENCODER_STEPS_INT/lead);
      reverseHelixPhases.push_back(spindleModulo(ticksAtReference));
    }
    if (previous==4 && !reverse && diamondReturning && opIndex==1)
      assert(z.pos<z.leftStop); // First taper hits X before the Z stop.
  }
  assert(!isOn && taperLegs==4 && reverseHelixPhases.size()==2);
  int phaseDifference=abs(reverseHelixPhases[0]-reverseHelixPhases[1]);
  assert(phaseDifference<=1 || phaseDifference>=ENCODER_STEPS_INT-1);
  // Setup: stopped/running RPM, reject over maximum, reject too-small ends,
  // symmetric input, and TPI distances expressed in IN rather than reciprocal.
  prepare(3,1,true);int planned=rpm;rpm=0;
  assert(confirmDiamondRpm(planned));assert(diamondCanStart());
  assert(!confirmDiamondRpm(0));assert(!confirmDiamondRpm(diamondSetupMaxRpm()+1));
  rpm=planned;assert(confirmDiamondRpm(-1) && diamondIntendedRpm==planned);
  long minimum=diamondMinimumEndDu();assert(!confirmDiamondEnds(minimum-10));
  assert(confirmDiamondEnds(minimum));assert(diamondLeadInDu==diamondLeadOutDu);
  assert(!confirmDiamondEnds(50000)); // 4000 steps = 10mm, 5+5 leaves zero
  measure=2;minimum=diamondMinimumEndDu();assert(minimum%254==0);
  assert(confirmDiamondEnds(minimum));assert(diamondCanStart());
  // No diamond-only in-cut RPM, reverse-spindle, or following-lag aborts.
  prepare(3,1,true);while(diamondState!=4)tick();
  rpm=100000;modeDiamond();assert(isOn);
  diamondTicks-=500;modeDiamond();assert(isOn);
  z.pos=0;modeDiamond();assert(isOn);
  long stoppedX=x.pos;setIsOnFromLoop(false);
  assert(!isOn && !z.pendingPos && !x.pendingPos && x.pos==stoppedX);
  std::cout<<"Shared H5 cut backend: phase, all starts/depths, directions, backlash, taper, immediate skip, setup and Stop checks passed\n";
}
