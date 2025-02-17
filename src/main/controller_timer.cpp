#include <Arduino.h>

#include "controller_timer.h"

#define DIAG_LVL DIAG_LVL_INFO
#define DIAG_PREFIX "ControllerTimer: "
#include "diag.h"

#define FAST_TICKS_PER_SLOW_TICK (CONTROLLER_TIMER_FAST_FREQ / CONTROLLER_TIMER_SLOW_FREQ)

ControllerTimer::ControllerTimer()
  : _fastHandler(NULL),
    _slowHandler(NULL),
    _currFastTicks(0),
    _fastHandlerRequest(0),
    _fastHandlerResponse(0) {}

void ControllerTimer::begin(ControllerTimerHandler_t fastHandler, ControllerTimerHandler_t slowHandler) {
  DIAG_INFO("Configuring TMR2 fastFreq %d, slowFreq %d", CONTROLLER_TIMER_FAST_FREQ, CONTROLLER_TIMER_SLOW_FREQ);

  _fastHandler = fastHandler;
  _slowHandler = slowHandler;

  noInterrupts();                                        // Disable interrupts while setting up
  TCCR2A = (1 << WGM21);                                 // CTC mode
  TCCR2B = (1 << CS21);                                  // Prescaler = 8 (2 MHz clock)
  OCR2A = (2000000 / (CONTROLLER_TIMER_FAST_FREQ)) - 1;  // Compute compare match value
  TIMSK2 = (1 << OCIE2A);                                // Enable Timer2 Compare Match Interrupt
  interrupts();                                          // Enable interrupts
}

/**
 * Registered ISR that triggers at CONTROLLER_TIMER_FAST_FREQ Hz
  */
ISR(TIMER2_COMPA_vect) {
  CtrlTimer.handler();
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

bool ControllerTimer::isExpired(uint16_t timer) {
  return (int16_t)(ticks() - timer) >= 0;
}

void ControllerTimer::initTimer(uint16_t& timer, uint16_t delayTicks) {
  timer = ticks() + delayTicks;
}

/**
 * Waits for fast ticks from the timer ISR and dispatches the fast-handler. Also waits for accumulated
 * slow ticks and dispatches the slow-handler. It returns after every slow period. This allows main-loop
 * code to operate at near-ISR speed w/o being in an ISR.
 */
void ControllerTimer::wait(uint16_t& timer, uint16_t delayTicks) {
  while (!schedule(timer, delayTicks)) {
    __asm__("nop");
  }
}

bool ControllerTimer::schedule(uint16_t& timer, uint16_t delayTicks) {
  if (isExpired(timer)) {
    timer += delayTicks;
    return true;
  }
  return false;
}

ControllerTimer CtrlTimer;
