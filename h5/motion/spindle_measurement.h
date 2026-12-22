#pragma once
#include <atomic>
#include <stdint.h>

// Shared measurement, not a second encoder ledger. One producer (the
// spindle capture ISR and its serialized enable/disable lifecycle);
// any number of nonblocking snapshot readers. Count is absolute,
// signed hardware PCNT count, never a callback ordinal or prediction.
// 32-bit microsecond timestamps use normal modulo subtraction.
// No GPIO, timer, task or test-fixture dependencies.
struct SpindleMeasurement {
  struct Sample { int32_t count; uint32_t observedUs; };
  // ESP32-S3 GCC does not advertise all 32-bit std::atomic operations
  // as always lock-free. Use only naturally aligned word loads/stores
  // here, never a read-modify-write or library mutex in the ISR. Verify
  // the linked compiler output for the selected firmware toolchain.
  static_assert(sizeof(std::atomic<uint32_t>)==4&&alignof(std::atomic<uint32_t>)>=4);
  static_assert(sizeof(std::atomic<int32_t>)==4&&alignof(std::atomic<int32_t>)>=4);
  static constexpr uint32_t maxAgeUs=750; // already-qualified capture freshness limit

  // Only the producer may call these. Invalidation is serialized with
  // capture disabled; no reset of sequence or raw PCNT.
  __attribute__((always_inline)) inline void publish(int32_t count,uint32_t observedUs) {
    write(count,observedUs,1);
  }
  __attribute__((always_inline)) inline void invalidate() { write(0,0,0); }

  // Never spin or wait for a producer/interrupt. A failed snapshot
  // means caller must obtain a direct measurement (not invent a count).
  bool read(Sample& out) const {
    const uint32_t s=sequence_.load(std::memory_order_acquire);
    if(s&1U)return false;
    const int32_t count=count_.load(std::memory_order_relaxed);
    const uint32_t time=time_.load(std::memory_order_relaxed);
    const uint32_t valid=valid_.load(std::memory_order_relaxed);
    std::atomic_thread_fence(std::memory_order_acquire);
    if(s!=sequence_.load(std::memory_order_acquire)||!valid)return false;
    out={count,time};
    return true;
  }

private:
  __attribute__((always_inline)) inline void write(int32_t count,uint32_t time,uint32_t valid) {
    // The capture interrupt is the sole writer; enable/disable is
    // serialized on the same core. No atomic RMW is needed.
    const uint32_t s=sequence_.load(std::memory_order_relaxed);
    sequence_.store(s+1,std::memory_order_relaxed);
    std::atomic_thread_fence(std::memory_order_seq_cst);
    count_.store(count,std::memory_order_relaxed);
    time_.store(time,std::memory_order_relaxed);
    valid_.store(valid,std::memory_order_relaxed);
    sequence_.store(s+2,std::memory_order_release);
  }
  std::atomic<uint32_t> sequence_{0},time_{0},valid_{0};
  std::atomic<int32_t> count_{0};
};

// Common consumer rule. A direct observation fences off all older
// snapshots, so a delayed ISR publication cannot look like a reversal.
// Age and ordering both use modular microsecond timestamps; timestamps
// separated by more than 2^31 us conservatively require a direct read.
struct SpindleMeasurementOrder {
  bool directSeen=false;
  uint32_t lastDirectEndUs=0;
  bool usable(const SpindleMeasurement::Sample& sample,uint32_t now) const {
    return uint32_t(now-sample.observedUs)<=SpindleMeasurement::maxAgeUs &&
           (!directSeen||int32_t(sample.observedUs-lastDirectEndUs)>0);
  }
  void directReadCompleted(uint32_t endUs){directSeen=true;lastDirectEndUs=endUs;}
};
