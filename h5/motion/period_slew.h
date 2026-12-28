#pragma once
#include <stdint.h>

// Quantized rate continuation. One bounded calculation per new goal or
// accepted period edit, never per pulse. The nominal 1ms rate increment
// selects a useful step size at both slow and fast rates. The actual
// eligible time is the ceiling of the exact rational frequency change
// divided by the acceleration limit, NOT the nominal interval.
struct PeriodSlewStep {
 uint32_t period=0;
 uint64_t waitUs=0;
};
__attribute__((always_inline)) inline PeriodSlewStep nextPeriodSlew(uint32_t clock,uint32_t accel,uint32_t current,uint32_t goal){
 if(!clock||!accel||!current||!goal||current>UINT16_MAX||goal>UINT16_MAX||clock>80000000U)
   return {};
 if(current==goal)return {current,0};
 // For a nominal 1ms change, |dp| ~= accel*p*p / (1000*clock).
 // At least one tick, so high-rate quantization cannot stall a ramp.
 const uint64_t denom=uint64_t(clock)*1000;
 const uint64_t numer=uint64_t(accel)*current*current;
 uint64_t step=numer/denom+(numer%denom>=((denom+1)/2)?1:0);
 if(!step)step=1;
 const uint32_t distance=current>goal?current-goal:goal-current;
 if(step>distance)step=distance;
 const uint32_t next=current>goal?current-uint32_t(step):current+uint32_t(step);
 // |clock/next - clock/current| / accel, in microseconds. Rounded
 // upward including fractional microseconds; all arithmetic exact.
 const uint64_t n=uint64_t(clock)*1000000*step;
 const uint64_t d=uint64_t(accel)*current*next;
 return {next,n/d+(n%d!=0)};
}
