#pragma once
#include <Arduino.h>
#include <driver/mcpwm_cap.h>
#include <driver/pulse_cnt.h>
#include <esp_timer.h>
#include <esp_rom_sys.h>
#include <esp_rom_gpio.h>
#include <soc/gpio_pins.h>
#include <soc/gpio_sig_map.h>
#include <atomic>
#include <algorithm>
#include "spindle_measurement.h"
#include "spindle_fit.h"

namespace motion {

// Spindle edge capture.
// Allocate/enable/calibrate/disable on the same (core 0) task; one ISR
// producer and one motion-worker consumer. No synthetic source oracle,
// count clear, motor command, or lock shared with H5's main loop.
struct CaptureEvent { uint32_t ticks, callbackUs; int32_t count; };
struct CaptureOwner {
 static constexpr unsigned ringSize=512;
 pcnt_unit_handle_t pc=nullptr;
 SpindleMeasurement* shared=nullptr;
 mcpwm_cap_timer_handle_t timer=nullptr;
 mcpwm_cap_channel_handle_t ch=nullptr,calCh=nullptr;
 const char* clockSync="NONE"; // how the capture clock was lined up with the CPU clock
 bool te=false,ts=false,ce=false,cale=false;
 uint32_t captureHz=0,calTick=0,calWidth=0,calUncertaintyUs=0;
 int64_t calUs=0;
 std::atomic<uint32_t> calSeq{0},calValue{0},head{0},tail{0},drops{0},readErrors{0};
 CaptureEvent ring[ringSize]{};
 CaptureOwner()=default;
 CaptureOwner(const CaptureOwner&)=delete;
 CaptureOwner& operator=(const CaptureOwner&)=delete;

 static bool onCapture(mcpwm_cap_channel_handle_t,const mcpwm_capture_event_data_t*,void*);
 static bool onCal(mcpwm_cap_channel_handle_t,const mcpwm_capture_event_data_t*,void*);
 __attribute__((always_inline)) bool read(int32_t& out)const{
   int count=0;if(!pc||pcnt_unit_get_count(pc,&count)!=ESP_OK)return false;
   out=count;return true;
 }
 // Only one from before `until`, if given.
 __attribute__((always_inline)) bool pop(CaptureEvent& e,uint32_t until=0){
   const uint32_t t=tail.load(std::memory_order_relaxed),h=head.load(std::memory_order_acquire);
   if(t==h)return false;
   e=ring[t&(ringSize-1)];
   if(until&&int32_t(e.callbackUs-until)>0)return false;
   tail.store(t+1,std::memory_order_release);return true;
 }
 // Resolve the 80MHz counter wrap using the callback timestamp, not the
 // sign of a difference from the original calibration (~26.8s limit).
 // Callback time is only used to identify the wrap; hardware captured
 // ticks determine the sub-microsecond timestamp. Consumer must drain
 // within the existing freshness limit and check association age.
 __attribute__((always_inline)) int64_t tickToCpu10(uint32_t value,uint32_t callbackUs,int64_t now)const{
   const int64_t cb=now+int32_t(callbackUs-uint32_t(now));
   const uint32_t predicted=calTick+uint32_t(cb-calUs)*80U;
   return cb*10+int64_t(int32_t(value-predicted))/8;
 }
 bool calibrate(bool initial){
   uint32_t best=UINT32_MAX,value=0;int64_t midpoint=0;
   for(unsigned i=0;i<8;++i){
     const uint32_t prev=calSeq.load(std::memory_order_acquire);
     const int64_t before=esp_timer_get_time();
     if(mcpwm_capture_channel_trigger_soft_catch(calCh)!=ESP_OK)return false;
     const int64_t after=esp_timer_get_time();
     while(calSeq.load(std::memory_order_acquire)==prev&&esp_timer_get_time()-after<1000)esp_rom_delay_us(5);
     if(calSeq.load(std::memory_order_acquire)!=prev+1)return false;
     const uint32_t width=uint32_t(after-before);
     if(width<best){best=width;value=calValue.load(std::memory_order_relaxed);midpoint=(before+after)/2;}
   }
   if(best>10)return false;
   if(initial){calTick=value;calUs=midpoint;calWidth=best;calUncertaintyUs=(best+1)/2+2;return true;}
   const int64_t error=tickToCpu10(value,uint32_t(midpoint),midpoint)/10-midpoint;
   return std::abs(error)<=int64_t(calUncertaintyUs+(best+1)/2+2);
 }
 // Must be idle and called on the intended ISR core; check failure and
 // release before attempting another initialization. Owner never
 // changes the H5 PCNT's configuration or accumulator.
 bool allocate(pcnt_unit_handle_t spindle,SpindleMeasurement& measurement,gpio_num_t aPin){
   if(pc||!spindle)return false;
   pc=spindle;shared=&measurement;
   mcpwm_capture_timer_config_t tc{};tc.group_id=0;tc.clk_src=MCPWM_CAPTURE_CLK_SRC_DEFAULT;tc.resolution_hz=80000000;
   if(mcpwm_new_capture_timer(&tc,&timer)!=ESP_OK||
      mcpwm_capture_timer_get_resolution(timer,&captureHz)!=ESP_OK||captureHz!=80000000)return false;
   mcpwm_capture_channel_config_t cfg{};cfg.gpio_num=aPin;cfg.prescale=1;cfg.intr_priority=2;
   cfg.flags.pos_edge=true;cfg.flags.neg_edge=true;cfg.flags.io_loop_back=false;
   if(mcpwm_new_capture_channel(timer,&cfg,&ch)!=ESP_OK)return false;
   mcpwm_capture_event_callbacks_t cb{};cb.on_cap=onCapture;
   if(mcpwm_capture_channel_register_event_callbacks(ch,&cb,this)!=ESP_OK)return false;
   // A second channel, triggered only by software, reads the capture clock. It
   // needs no pin. If the driver insists on one, borrow A and then disconnect it.
   cfg.gpio_num=-1;cfg.flags.neg_edge=false;
   cb.on_cap=onCal;clockSync="NO_PIN";
   if(mcpwm_new_capture_channel(timer,&cfg,&calCh)!=ESP_OK){
     calCh=nullptr;cfg.gpio_num=aPin;clockSync="DISCONNECTED";
     if(mcpwm_new_capture_channel(timer,&cfg,&calCh)!=ESP_OK)return false;
     esp_rom_gpio_connect_in_signal(GPIO_MATRIX_CONST_ZERO_INPUT,PWM0_CAP1_IN_IDX,false);
   }
   if(mcpwm_capture_channel_register_event_callbacks(calCh,&cb,this)!=ESP_OK||
      mcpwm_capture_timer_enable(timer)!=ESP_OK)return false;
   te=true;
   if(mcpwm_capture_timer_start(timer)!=ESP_OK)return false;ts=true;
   if(mcpwm_capture_channel_enable(calCh)!=ESP_OK)return false;cale=true;
   bool lined=false;
   for(unsigned i=0;i<20&&!lined;++i)lined=calibrate(true); // anything can interrupt it
   if(!lined)return false;
   shared->invalidate();
   return true;
 }
 // Each spindle edge costs an interrupt, so capture only runs while it is needed.
 bool setActive(bool on){
   if(on==ce)return true;
   if((on?mcpwm_capture_channel_enable(ch):mcpwm_capture_channel_disable(ch))!=ESP_OK)return false;
   ce=on;if(!on)shared->invalidate();
   return true;
 }
};
} // namespace motion
