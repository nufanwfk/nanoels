#pragma once
#include <Arduino.h>
#include <atomic>
#include <soc/gpio_struct.h>
// Counts a handwheel or a knob with a pin interrupt instead of a hardware counter.
// Same scale and direction as H5's counter setup: one count per edge of A.
// Contact bounce on A counts up and back down again.
struct SoftEncoder {
 std::atomic<int32_t> count{0};
 uint8_t pinA=0,pinB=0,last=0;
 static inline __attribute__((always_inline)) uint32_t level(uint8_t pin){
   return pin<32?(GPIO.in>>pin)&1U:(GPIO.in1.val>>(pin-32))&1U;
 }
 static void isr(void* arg);
 void begin(uint8_t a,uint8_t b){
   pinMode(a,INPUT_PULLUP);pinMode(b,INPUT_PULLUP);
   pinA=a;pinB=b;last=uint8_t(level(a));
   attachInterruptArg(digitalPinToInterrupt(a),isr,this,CHANGE);
 }
};
