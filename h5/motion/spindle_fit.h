#pragma once
#include <stdint.h>
#include <cmath>
#include <algorithm>

// Spindle position and speed from a short window of timed encoder edges.
namespace els_rmt_phase {
using Tick=int64_t;
constexpr Tick ticksPerSecond=10000000;
struct Sample {Tick time=0;double count=0,rate=0;};

// Identical least-squares fit over the supplied observation window. The
// caller maintains the 5 ms sample history; no allocation in this math.
template<class Container>
__attribute__((always_inline)) inline Sample fit(const Container& history,Tick now,double previousRate) {
    // Encoder observations are integral counts. Accumulate the centered
    // regression in ticks/counts, with only the final divisions in double.
    // Same least-squares estimate; avoid software doubles per history item.
    int64_t sx=0,sy=0,sxx=0,sxy=0;
    const int64_t first=int64_t(history.front().count);
    for(const auto&s:history){
        int64_t x=s.time-now,y=int64_t(s.count)-first;
        sx+=x;sy+=y;sxx+=x*x;sxy+=x*y;
    }
    const int64_t n=history.end()-history.begin(),denom=n*sxx-sx*sx;
    const double perTick=denom>0?double(n*sxy-sx*sy)/double(denom):previousRate/ticksPerSecond;
    const double slope=perTick*ticksPerSecond;
    const double observed=history.back().count;
    const double fitted=history.front().count+(double(sy)-perTick*double(sx))/double(n);
    // Counts are doubled, so this is half a count either way.
    return {now,std::clamp(fitted,observed-1.,observed+1.),slope};
}
}
