#pragma once
#include <driver/pulse_cnt.h>
#include "command_slot.h"
#include "spindle_measurement.h"
#include "flash_gate.h"
// The task that makes the steps. Moves are handed over through the slots.
namespace motion {
// Up to this many encoder counts per second every edge is timed. Above it the count
// is read at regular times.
constexpr uint32_t maxEdgeRate=4400;
// The low part of each step and the shortest high part after it, in tenths of a
// microsecond. Drivers need both to last long enough. Together they limit the rate.
constexpr uint32_t minPulse=25,maxPulse=200;
constexpr uint32_t maxStepRate(uint32_t pulse,uint32_t gap){return 10000000/(pulse+gap);}
constexpr unsigned axisCount=3; // Z, X, Y
extern CommandSlot slots[axisCount];
extern SpindleMeasurement spindleMeasurement;
// In setup(), with the step pins high and before the motors are enabled.
// yStep is -1 without a Y axis.
bool startWorker(int zStep,int xStep,int yStep,uint32_t pulse,uint32_t gap);
// On core 0, once the spindle counter runs. aPin is the encoder's A.
bool startCapture(pcnt_unit_handle_t spindle,int aPin);
// Connects the step pin to the worker's pulses, or back to digitalWrite(). Both are
// high at rest. Only while the axis is at rest.
void ownStepPin(unsigned axis,bool own);
void needSpindle(bool on);
void restartSpindle(); // the count was cleared
void wakeWorker();
}
