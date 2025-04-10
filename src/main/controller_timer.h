#ifndef CONTROLLER_TIMER_H
#define CONTROLLER_TIMER_H

#include <Arduino.h>

#define CONTROLLER_TIMER_TARGET_FAST_FREQ 10240U
#define CONTROLLER_TIMER_TARGET_SLOW_FREQ 1024U

// The theoretical number of base ticks (running at 2 MHz) per every 10240 Hz
#define CONTROLLER_TIMER_EXPECTED_BASE_TICKS_PER_TICK 195.3125

// The actual number of base ticks (running at 2 MHz) per every 10240 Hz, on account of truncation
#define CONTROLLER_TIMER_ACTUAL_BASE_TICKS_PER_TICK 195.0

// Uses the compiler to make an error factor in any Q-size
#define CONTROLLER_TIMER_ERROR_FACTOR(Q)                                                                                                             \
  ((CONTROLLER_TIMER_ACTUAL_BASE_TICKS_PER_TICK - CONTROLLER_TIMER_EXPECTED_BASE_TICKS_PER_TICK) / CONTROLLER_TIMER_EXPECTED_BASE_TICKS_PER_TICK) *  \
      (1UL << Q);

#define CONTROLLER_TIMER_FAST_TICKS_PER_SLOW_TICK (CONTROLLER_TIMER_TARGET_FAST_FREQ / CONTROLLER_TIMER_TARGET_SLOW_FREQ)

#define MS_TO_TICKS(ms) ((ms) * (CONTROLLER_TIMER_TARGET_SLOW_FREQ / 1000U))

typedef void (*ControllerTimerFastHandler_t)(uint8_t tickPhase);
typedef void (*ControllerTimerSlowHandler_t)();

typedef uint16_t Timer_t;

class ControllerTimer {

public:
  static inline ControllerTimer& instance() {
    static ControllerTimer instance;
    return instance;
  }

  void init(ControllerTimerFastHandler_t fastHandler, ControllerTimerSlowHandler_t slowHandler);

  inline uint16_t ticks() {
    noInterrupts();
    uint16_t copySlowTicks = _slowTicks;
    interrupts();
    return copySlowTicks;
  }

  bool slowTriggered();

  void handler();

  static bool schedule(Timer_t& timer, uint16_t delayTicks);

  static void wait(Timer_t& timer, uint16_t delayTicks);

  static void initTimer(Timer_t& timer, uint16_t delayTicks = 0);

  static bool isExpired(Timer_t timer);

private:
  ControllerTimer();

  uint8_t _currFastTicks;
  uint32_t _fastHandlerRequest;
  uint32_t _fastHandlerResponse;
  uint16_t _slowTicks;

  ControllerTimerFastHandler_t _fastHandler;
  ControllerTimerSlowHandler_t _slowHandler;
};

#endif CONTROLLER_TIMER_H