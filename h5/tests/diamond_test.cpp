#include "../diamond.h"
#include <cassert>
#include <iostream>
int main() {
  diamond::Limits p;
  assert(!p.valid());
  p.span=10000; p.lead=600; p.acceleration=50000; p.speed=10000; p.encoderSteps=4400;
  assert(p.valid());
  for (double in : {100.,400.,1000.}) for (double out : {100.,700.}) {
    assert(diamond::usable(p.span,in,out));
    int rpm=diamond::maximumRpm(p,fmin(in,out));
    assert(rpm>0 && diamond::minimumEnd(p,rpm)<=fmin(in,out));
    double previous=0;
    for (double u=0;u<p.span+in+out;u+=.25) {
      double q=diamond::position(u,p.span,in,out);
      assert(q>=previous && q>=0 && q<=p.span);
      if (u>=2*in && u<=p.span+in-out) assert(fabs(q-(u-in))<1e-8);
      previous=q;
    }
    assert(diamond::position(p.span+in+out,p.span,in,out)==p.span);
  }
  assert(!diamond::usable(100,50,50));
  assert(!diamond::usable(99,50,50));
  assert(!diamond::usable(101,0,50));
  assert(!diamond::usable(NAN,1,1));
  p.acceleration=0;assert(diamond::maximumRpm(p,1000)==0);p.acceleration=50000;
  for (int n : {1,3,9,124}) for (int s=0;s<n;s++) for (double offset : {0.,37.5,-90.,720.}) {
    int phase=diamond::phase(s,n,4400,offset);
    assert(phase>=0 && phase<4400);
    auto at=diamond::nextPhase(10000,4399,phase,4400);
    assert(at>=10000 && at<14400 && (4399+int(at-10000))%4400==phase);
    assert(diamond::phase(s,n,4400,offset)==diamond::phase(s,n,4400,offset+360));
  }
  std::cout<<"Diamond planner: asymmetric ends, limits, pitch ramps, phases and rounding passed\n";
}
