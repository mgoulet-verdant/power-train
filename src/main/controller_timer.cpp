#include <Arduino.h>

#include "controller_timer.h"

#define DIAG_LVL DIAG_LVL_INFO
#define DIAG_PREFIX "ControllerTimer: "
#include "diag.h"

// The goal is to achieve as close to a 10240 Hz frequency so that time-related calculations can use simple fixed-point
// math, e.g. computing a derivative. The full 16 MHz running into an 8-bit CTC-mode counter (even at a larger value),
// is too fast (e.g. > 70 Khz), and would use to much CPU. However, at the lower frequency 2 MHz, a CTC compare value of
// 195 yields 10256.4102 Hz frequency, which is 0.16% error. For non-critical controls, this is quite acceptable. Higher
// level software can factor this error in by requesting slightly longer distances or slightly slower speeds to
// compensate. and achieve more accurate timing.

// A simple divide into the 16 MHz base clock results in a 1562.5 tick count, which exceeds the 255

// max value of the 8-bit OCR2A register. To minimize error, we can divide this value by 7 to get 223, which is results
// in a 1561 tick count value. This results in a 71749 Hz update, which then counts to 7, to get a 10249 Hz fast-update,
// and then counts to 70 to get a 1025.0 Hz slow-update. This is a 0.1% error, which is acceptable for motor control.
// Higher level software can use timer 0 or some other RTC to accommodate.
#define FAST_TICK_

// The target "fast-tick" frequency is 10240 Hz. The largest base frequency that can be used before overflowing 8-bits
// for the OCR register is 2 MHz, which results in a base-ticks per fast-tick of 195.3125 (the next frequency up is 16
// MHz, which would result in a number that cannot fit in 8-bits). Therefore, the OCR will be set to 195, which results
// in a true fast-tick rate of 10256.4102564 Hz. This amounts to a fast-tick error rate factor of 0.0016, which amounts
// to about 138 seconds too fast per day.
//
// In 32-bits as Q18, this computes (by the compiler) to an error factor of 9.7E10-9, which is 844 uS/day of slipped
// time error, which is by far better than the accuracy of the clock within the Nano.
#define ACTUAL_FAST_TICK_FREQ 10256.4102564

#define BASE_FREQ 2000000UL

#define TARGET_BASE_TICKS_PER_FAST_TICK_Q14 (BASE_FREQ / 10UL) * (1UL << 14) / (CONTROLLER_TIMER_TARGET_FAST_FREQ / 10UL) // 195.3125*Q14

#define FAST_TICKS_PER_SLOW_TICK (CONTROLLER_TIMER_TARGET_FAST_FREQ / CONTROLLER_TIMER_TARGET_SLOW_FREQ)

ControllerTimer::ControllerTimer()
  : _fastHandler(NULL),
    _slowHandler(NULL),
    _currFastTicks(0),
    _fastHandlerRequest(0),
    _fastHandlerResponse(0) {
}

void ControllerTimer::init(ControllerTimerHandler_t fastHandler, ControllerTimerHandler_t slowHandler) {
  DIAG_INFO("Configuring TMR2 fastFreq %d, slowFreq %d", CONTROLLER_TIMER_TARGET_FAST_FREQ, CONTROLLER_TIMER_TARGET_SLOW_FREQ);

  _fastHandler = fastHandler;
  _slowHandler = slowHandler;

  const uint32_t trueOcr = ((200000UL) * (1UL << 14)) / (1024UL);
  DIAG_INFO("True OCR Q14: %lu", trueOcr);

  // const int16_t targetSpeedQ4 = 64 * (1U << 4);
  // const int32_t errorFactor = ((195.3125 - 195.0) / 195.3125) * (1UL << 30);
  // const int32_t actualSpeedQ34 = (int32_t)targetSpeedQ4 * errorFactor;
  // DIAG_INFO("targetSpeedQ4=%d, errorFactor=%ld, actualSpeed=%ld", targetSpeedQ4, errorFactor, actualSpeedQ34);

  // const uint8_t wgm = 2;          // CTC mode
  // const uint8_t clockSelect = 1;  // no-prescaler; 16 MHz

  // noInterrupts();                                                        // Disable interrupts while setting up
  // TCCR2A = (wgm & 0x3U) << WGM20;                                        // Lower 2 bits of WGM
  // TCCR2B = ((wgm & 0x4U >> 2) << WGM22) | ((clockSelect & 7U) << CS20);  // Upper bit of WGM + prescaler
  // OCR2A = (16000000U / (CONTROLLER_TIMER_TARGET_FAST_FREQ)) - 1;         // Compute compare match value
  // TIMSK2 = (1 << OCIE2A);                                                // Enable Timer2 Compare Match Interrupt

  // interrupts();  // Enable interrupts

  noInterrupts();                                              // Disable interrupts while setting up
  TCCR2A = (1 << WGM21);                                       // CTC mode
  TCCR2B = (1 << CS21);                                        // Prescaler = 8 (2 MHz clock)
  OCR2A = (2000000 / (CONTROLLER_TIMER_TARGET_FAST_FREQ)) - 1; // Compute compare match value
  TIMSK2 = (1 << OCIE2A);                                      // Enable Timer2 Compare Match Interrupt
  interrupts();                                                // Enable interrupts
}

/**
 * Registered ISR that triggers at CONTROLLER_TIMER_FAST_FREQ Hz
 */
ISR(TIMER2_COMPA_vect) {
  ControllerTimer::instance().handler();
}

void ControllerTimer::handler() {
  _fastHandlerRequest++;

  _fastHandler();

  _currFastTicks++;

  if (_currFastTicks >= FAST_TICKS_PER_SLOW_TICK) {
    _currFastTicks = 0U;
    _slowHandler();
    _slowTicks++;
  }
}

bool ControllerTimer::isExpired(Timer_t timer) {
  return (int16_t)(ControllerTimer::instance().ticks() - timer) >= 0;
}

void ControllerTimer::initTimer(Timer_t& timer, uint16_t delayTicks) {
  timer = ControllerTimer::instance().ticks() + delayTicks;
}

/**
 * Waits for fast ticks from the timer ISR and dispatches the fast-handler. Also waits for accumulated
 * slow ticks and dispatches the slow-handler. It returns after every slow period. This allows main-loop
 * code to operate at near-ISR speed w/o being in an ISR.
 */
void ControllerTimer::wait(Timer_t& timer, uint16_t delayTicks) {
  while (!schedule(timer, delayTicks)) {
    __asm__("nop");
  }
}

bool ControllerTimer::schedule(Timer_t& timer, uint16_t delayTicks) {
  if (isExpired(timer)) {
    timer += delayTicks;
    return true;
  }
  return false;
}