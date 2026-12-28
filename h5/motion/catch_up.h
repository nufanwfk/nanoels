#pragma once
// Extra speed that brings an axis back to its line without overshooting it.
// Included by the motion worker, inside an unnamed namespace.
struct CatchUp {
 static constexpr float gain=50.f,reserveFactor=.8f,tolerance=1.f;
 // Assume a change in spindle speed lasts at most this long. Small errors
 // close sooner, so it counts in full; over a long catch-up it averages out.
 static constexpr float changeSeconds=.1f;
 // Square root without the flash-resident library call.
 static IRAM_ATTR float root(float x){
   if(!(x>0))return 0;
   union{float f;uint32_t u;}v{x};v.u=0x1fbd1df5U+(v.u>>1);
   for(int i=0;i<3;++i)v.f=.5f*(v.f+x/v.f);
   return v.f;
 }
 // Positive error: the axis is behind. feedAccel is how fast the matched
 // speed itself is changing, in steps/s^2.
 static IRAM_ATTR float speed(float error,float acceleration,float deceleration,float feedAccel){
   const float x=error<0?-error:error;
   if(x<=tolerance)return 0.f;
   // Behind: the extra speed is shed by slowing toward the feed, which is
   // easier if the feed is rising. Ahead: the reverse.
   const float limit=error>0?deceleration:acceleration;
   // Distance closed in changeSeconds. Closing time grows as its square root.
   const float near=.5f*reserveFactor*limit*changeSeconds*changeSeconds;
   if(x>near)feedAccel*=root(near/x);
   float shed=error>0?limit+feedAccel:limit-feedAccel;
   if(shed<.15f*limit)shed=.15f*limit;
   shed*=reserveFactor;
   const float knee=shed/(gain*gain);
   const float extra=x<=knee?gain*x:root(2.f*shed*(x-.5f*knee));
   return error>0?extra:-extra;
 }
};
