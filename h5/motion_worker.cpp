// Makes the steps for axis_motion.h with the RMT hardware. A finite number of steps
// is granted at a time, 750 us at most, and renewed every 100 us while everything is
// in order. If this task, loop() or the spindle readings stop, so do the axes.
#include <Arduino.h>
#include <driver/gpio.h>
#include <driver/gptimer.h>
#include <driver/pulse_cnt.h>
#include <driver/rmt_tx.h>
#include <esp_rom_gpio.h>
#include <esp_timer.h>
#include <hal/rmt_ll.h>
#include <new>
#include <soc/gpio_sig_map.h>
#include <soc/gpio_struct.h>
#include "motion/capture_owner.h"
#include "motion/soft_encoder.h"
#include "motion/worker.h"
extern "C" { extern volatile uint32_t RMTMEM[8][48]; }

FlashGate flashGate;

namespace motion {
CommandSlot slots[axisCount];
SpindleMeasurement spindleMeasurement;
namespace {
gpio_num_t pins[axisCount];
#include "motion/axis.h"
#include "motion/spindle_tracker.h"
#include "motion/catch_up.h"
#include "motion/controller.h"

MotionAxis axes[axisCount];
CaptureOwner* capture=nullptr;
TaskHandle_t workerTask=nullptr;
std::atomic<bool> spindleNeeded{false},captureOn{false};
std::atomic<uint32_t> captureRuns{0};

bool IRAM_ATTR timerWake(gptimer_handle_t,const gptimer_alarm_event_data_t*,void* task){
 BaseType_t woken=pdFALSE;vTaskNotifyGiveFromISR(static_cast<TaskHandle_t>(task),&woken);return woken==pdTRUE;
}

// Times encoder edges while a move needs the spindle and it is slow enough for that.
// Stays on the core that takes the interrupts.
void captureTask(void*){
 constexpr uint32_t backRate=3900; // so that it doesn't keep switching
 int last=0;int64_t lastAt=0;
 for(;;){
   vTaskDelay(pdMS_TO_TICKS(10));
   int count=0;
   if(pcnt_unit_get_count(capture->pc,&count)!=ESP_OK)continue;
   const int64_t now=esp_timer_get_time();
   const uint32_t moved=abs(int32_t(uint32_t(count)-uint32_t(last)));
   const uint64_t rate=uint64_t(moved)*1000000/uint64_t(max(int64_t(1),now-lastAt));
   last=count;lastAt=now;
   const bool on=spindleNeeded.load()&&rate<=(capture->ce?maxEdgeRate:backRate);
   if(on==capture->ce)continue;
   // The worker must not expect edges while they are off.
   if(!on){captureOn.store(false);vTaskDelay(pdMS_TO_TICKS(2));}
   if(!capture->setActive(on)||!on)continue;
   captureRuns.fetch_add(1);captureOn.store(true);
 }
}

// A move that follows the spindle waits until its readings are good. Other moves do
// not need them.
__attribute__((always_inline)) inline bool ready(unsigned i,SpindleTracker& spindle){
 return slots[i].state.load(std::memory_order_acquire)==CommandSlot::Published&&
   (!slots[i].command.follow||slots[i].command.source!=Move::Spindle||(slots[i].command.resume?spindle.usable():spindle.steady()));
}
void IRAM_ATTR __attribute__((noinline)) accept(MotionService& service,unsigned i){
 Move move;
 if(!slots[i].validLease(uint32_t(esp_timer_get_time()))||!slots[i].acquire(move))return;
 if(!axes[i].begin(move)||!service.bind(i,axes[i],slots[i])){
   slots[i].reason.store(axes[i].failure?axes[i].failure:"BIND");
   slots[i].state.store(CommandSlot::Faulted,std::memory_order_release);
 }
}
uint32_t trackedRuns=0;
// In internal memory, with everything it calls on each wake.
void IRAM_ATTR __attribute__((noinline)) runMoves(MotionService& service){
 SpindleTracker& spindle=service.spindle;
 for(unsigned i=0;i<axisCount;++i)if(ready(i,spindle))accept(service,i);
 while(!service.idle()){
   ulTaskNotifyTake(pdTRUE,pdMS_TO_TICKS(2));
   service.wake(esp_timer_get_time(),false);
   for(unsigned i=0;i<axisCount;++i)if(service.channels[i].motion&&service.channels[i].done)service.clear(i);
   // Nothing follows the spindle now, so it can start again after bad readings, or
   // when edges have just been turned on.
   if((spindle.fault||trackedRuns!=captureRuns.load(std::memory_order_relaxed))&&!service.anyFollowsSpindle()){trackedRuns=captureRuns.load();spindle.recover();}
   // A new move for a free axis, with the other one already renewed.
   for(unsigned i=0;i<axisCount;++i)if(!service.channels[i].motion&&!service.stopping&&ready(i,spindle))accept(service,i);
 }
}

void worker(void* timerPointer){
 gptimer_handle_t timer=static_cast<gptimer_handle_t>(timerPointer);
 while(!capture)vTaskDelay(1);
 static SpindleTracker spindle(*capture);
 int64_t lastFit=0;
 bool ticking=false;
 for(;;){
   bool wanted=spindleNeeded.load();
   for(const auto& slot:slots)wanted|=slot.state.load()==CommandSlot::Published;
   if(wanted!=ticking&&(wanted?gptimer_start(timer):gptimer_stop(timer))==ESP_OK)ticking=wanted;
   ulTaskNotifyTake(pdTRUE,ticking?pdMS_TO_TICKS(10):portMAX_DELAY);
   if(!ticking)continue; // woken up for work, so start the timer first
   if(spindleNeeded.load()){
     if(trackedRuns!=captureRuns.load()){trackedRuns=captureRuns.load();spindle.recover();}
     const int64_t now=esp_timer_get_time();
     if(!spindle.observe(now,captureOn.load(),false))spindle.recover();
     if(now-lastFit>=3000){lastFit=now;spindle.fit();}
   }
   bool work=false;
   for(unsigned i=0;i<axisCount;++i)work|=ready(i,spindle);
   if(!work)continue;
   MotionService service(spindle,captureOn);
   runMoves(service);
 }
}
} // namespace

bool startWorker(int zStep,int xStep,int yStep,uint32_t pulse,uint32_t gap){
 if(pulse<minPulse||pulse>maxPulse||gap<minPulse||gap>maxPulse)return false;
 const int steps[axisCount]={zStep,xStep,yStep};
 for(unsigned i=0;i<axisCount;++i){
   axes[i].all=axes;
   if(steps[i]<0)continue; // Not connected.
   pins[i]=gpio_num_t(steps[i]);
   if(!axes[i].axis.attach(i,MotionAxis::clockHz))return false;
   axes[i].lowTicks=pulse*(MotionAxis::clockHz/10000000);axes[i].gapTicks=gap*(MotionAxis::clockHz/10000000);
   ownStepPin(i,false);
 }
 gptimer_handle_t timer=nullptr;
 gptimer_config_t config{};config.clk_src=GPTIMER_CLK_SRC_DEFAULT;config.direction=GPTIMER_COUNT_UP;config.resolution_hz=1000000;
 gptimer_event_callbacks_t callbacks{};callbacks.on_alarm=timerWake;
 gptimer_alarm_config_t alarm{};alarm.alarm_count=wakeUs;alarm.reload_count=0;alarm.flags.auto_reload_on_alarm=true;
 if(gptimer_new_timer(&config,&timer)!=ESP_OK)return false;
 // Same core as loop(), above it. It waits for startCapture().
 if(xTaskCreatePinnedToCore(worker,"motion",10000,timer,20,&workerTask,1)!=pdPASS)return false;
 return gptimer_register_event_callbacks(timer,&callbacks,workerTask)==ESP_OK&&
   gptimer_set_alarm_action(timer,&alarm)==ESP_OK&&gptimer_enable(timer)==ESP_OK;
}
bool startCapture(pcnt_unit_handle_t spindle,int aPin){
 auto* owner=new(std::nothrow) CaptureOwner;
 if(!owner||!owner->allocate(spindle,spindleMeasurement,gpio_num_t(aPin)))return false;
 capture=owner;
 return xTaskCreatePinnedToCore(captureTask,"spindleCapture",3000,nullptr,10,nullptr,0)==pdPASS;
}
void ownStepPin(unsigned axis,bool own){
 esp_rom_gpio_connect_out_signal(pins[axis],own?RMT_SIG_OUT0_IDX+axes[axis].axis.ch:SIG_GPIO_OUT_IDX,false,false);
}
void needSpindle(bool on){
 if(on&&!spindleNeeded.load())captureRuns.fetch_add(1); // old readings are no use
 spindleNeeded.store(on);
}
void restartSpindle(){captureRuns.fetch_add(1);}
void wakeWorker(){if(workerTask)xTaskNotifyGive(workerTask);}

// Out of line, because the compiler can't place inline interrupt code in internal memory.
bool IRAM_ATTR CaptureOwner::onCapture(mcpwm_cap_channel_handle_t,const mcpwm_capture_event_data_t* e,void* arg){
 auto& s=*static_cast<CaptureOwner*>(arg);
 const int64_t start=esp_timer_get_time();int count=INT32_MIN;
 if(pcnt_unit_get_count(s.pc,&count)!=ESP_OK){
   s.shared->invalidate();
   s.readErrors.fetch_add(1,std::memory_order_relaxed);
 }else s.shared->publish(count,uint32_t(start));
 const uint32_t h=s.head.load(std::memory_order_relaxed),t=s.tail.load(std::memory_order_acquire);
 if(h-t>=ringSize)s.drops.fetch_add(1,std::memory_order_relaxed);
 else{
   s.ring[h&(ringSize-1)]={e->cap_value,uint32_t(start),count};
   s.head.store(h+1,std::memory_order_release);
 }
 return false;
}
bool IRAM_ATTR CaptureOwner::onCal(mcpwm_cap_channel_handle_t,const mcpwm_capture_event_data_t* e,void* arg){
 auto& s=*static_cast<CaptureOwner*>(arg);
 s.calValue.store(e->cap_value,std::memory_order_relaxed);
 s.calSeq.fetch_add(1,std::memory_order_release);return false;
}
} // namespace motion

void IRAM_ATTR SoftEncoder::isr(void* arg){
 auto& e=*static_cast<SoftEncoder*>(arg);
 const uint32_t a=level(e.pinA);
 if(a==e.last)return;
 e.last=uint8_t(a);
 e.count.fetch_add(a==level(e.pinB)?1:-1,std::memory_order_relaxed);
}
