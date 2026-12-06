#include "manual_functions.h"

#include <rex/memory.h>
#include <rex/ppc/context.h>
#include <rex/ppc/func.h>
#include <rex/thread.h>

#include <atomic>
#include <chrono>
#include <cstdint>

#if defined(_WIN32)
#include <windows.h>
#else
#include <time.h>
#endif

#if defined(__i386__) || defined(__x86_64__) || defined(_M_IX86) || defined(_M_X64)
#include <immintrin.h>
#endif

namespace {

// Blocks for roughly half a millisecond without depending on the global timer
// resolution. Returns false if that's not possible on this system, in which case
// the caller must keep polling - an ordinary Sleep(1) may take 15.6 ms.
bool SleepHalfMillisecond() {
#if defined(_WIN32)
  struct Timer {
    // CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, Windows 10 1803 and newer.
    HANDLE handle = CreateWaitableTimerExW(nullptr, nullptr, 0x00000002, TIMER_ALL_ACCESS);
    ~Timer() {
      if (handle) {
        CloseHandle(handle);
      }
    }
  };
  static thread_local Timer timer;
  if (!timer.handle) {
    return false;
  }
  LARGE_INTEGER due_time;
  due_time.QuadPart = -5000;  // 100 ns units, relative.
  return SetWaitableTimer(timer.handle, &due_time, 0, nullptr, nullptr, FALSE) &&
         WaitForSingleObject(timer.handle, 2) != WAIT_FAILED;
#else
  // Woken within the 50 us default timer slack.
  timespec duration = {0, 500000};
  return clock_nanosleep(CLOCK_MONOTONIC, 0, &duration, nullptr) == 0;
#endif
}

}  // namespace

void Rb1GuestPollPause() {
  // The guest waits for GPU progress with 4 iterations of 8 `db16cyc` per poll,
  // which is nearly all of the main thread's time. The predicate, the 5000-tick
  // watchdog and the results of the guest routine are untouched here.
#if defined(__i386__) || defined(__x86_64__) || defined(_M_IX86) || defined(_M_X64)
  for (uint32_t i = 0; i < 8; ++i) {
    _mm_pause();
  }

  static thread_local uint32_t calls = 0;
  static thread_local uint32_t consecutive_polls = 0;
  static thread_local std::chrono::steady_clock::time_point last_poll{};
  if (++calls & 3u) {
    return;
  }

  // A new wait begins if something else was done between the polls. Keep short
  // waits spinning for their latency, and give the core away in long ones.
  const auto now = std::chrono::steady_clock::now();
  if (now - last_poll > std::chrono::microseconds(20)) {
    consecutive_polls = 0;
  }
  last_poll = now;
  if (++consecutive_polls < 64) {
    return;
  }
  if (!SleepHalfMillisecond()) {
    rex::thread::MaybeYield();
  }
  // Time spent sleeping is still a part of the same wait.
  last_poll = std::chrono::steady_clock::now();
#else
  std::atomic_signal_fence(std::memory_order_seq_cst);
  rex::thread::MaybeYield();
#endif
}

namespace rb1 {

// 824351B8: lwz r3, 0x20(r3)
// 824351BC: blr
void Sub824351B8(PPCContext& ctx, uint8_t* base) {
  ctx.r3.u64 = rex::memory::load_and_swap<uint32_t>(base + ctx.r3.u32 + 0x20);
}

// 8241F5B0: lwz r11, 0(r3)
// 8241F5B4: lwz r11, 0x10(r11)
// 8241F5B8: mtctr r11
// 8241F5BC: bctr
//
// A compact virtual-call thunk referenced through data rather than a direct
// branch, so the static scanner does not discover it as a function entry.
void Sub8241F5B0(PPCContext& ctx, uint8_t* base) {
  const uint32_t vtable = rex::memory::load_and_swap<uint32_t>(base + ctx.r3.u32);
  const uint32_t target = rex::memory::load_and_swap<uint32_t>(base + vtable + 0x10);
  ctx.ctr.u64 = target;
  ctx.last_indirect_target = target;
  rex::runtime::ResolveIndirectFunction(target)(ctx, base);
}

}  // namespace rb1
