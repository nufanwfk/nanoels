#pragma once
#include <Arduino.h>
#include <atomic>
// A flash write stops both processor cores for up to 30 ms, longer than an axis may
// run on its own. So nothing uses the flash while an axis moves, and no move starts
// while something does.
class FlashGate {
 std::atomic<int> state{0}; // number of moves, or -1 during a write
public:
 bool beginMove(){
   int n=state.load();
   while(n>=0)if(state.compare_exchange_weak(n,n+1))return true;
   return false;
 }
 void endMove(){state.fetch_sub(1);}
 bool beginWrite(){int none=0;return state.compare_exchange_strong(none,-1);}
 void endWrite(){state.store(0);}
};
extern FlashGate flashGate;
// Holds the flash until the end of the block. Waits for moves to finish, so not for
// loop(), and not for nesting.
struct FlashUse {
 FlashUse(){while(!flashGate.beginWrite())vTaskDelay(1);}
 ~FlashUse(){flashGate.endWrite();}
 FlashUse(const FlashUse&)=delete;
};
