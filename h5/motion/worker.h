#pragma once
#include <driver/pulse_cnt.h>
#include "command_slot.h"
#include "spindle_measurement.h"
#include "flash_gate.h"
// The task that makes the steps. Moves are handed over through the slots, Z then X.
namespace motion {
// Up to this many encoder counts per second every edge is timed. Above it the count
// is read at regular times.
constexpr uint32_t maxEdgeRate=4400;
// Leaves enough of each period for the step driver to see the pulse end.
constexpr uint32_t maxStepRate=70000;
extern CommandSlot slots[2];
extern SpindleMeasurement spindleMeasurement;
// In setup(), with the step pins high and before the motors are enabled.
bool startWorker(int zStep,int xStep);
// On core 0, once the spindle counter runs. aPin is the encoder's A.
bool startCapture(pcnt_unit_handle_t spindle,int aPin);
// Connects the step pin to the worker's pulses, or back to digitalWrite(). Both are
// high at rest. Only while the axis is at rest.
void ownStepPin(unsigned axis,bool own);
void needSpindle(bool on);
void restartSpindle(); // the count was cleared
void wakeWorker();
}
