#include "controller_timer.h"

#define DIAG_LVL DIAG_LVL_INFO
#define DIAG_PREFIX "ControllerTimer: "
#include "diag.h"

#define FAST_TICKS_PER_SLOW_TICK (CONTROLLER_TIMER_FAST_FREQ / CONTROLLER_TIMER_SLOW_FREQ)

ControllerTimer::ControllerTimer()
  : _fastHandler(NULL),
    _slowHandler(NULL),
    _currFastTicks(0) {}

void ControllerTimer::begin(ControllerTimerHandler_t fastHandler, ControllerTimerHandler_t slowHandler) {
  DIAG_INFO("Configuring TMR2 fastFreq %d, slowFreq %d", fastFreq, slowFreq);

  _fastHandler = fastHandler;
  _slowHandler = slowHandler;

  noInterrupts();                                        // Disable interrupts while setting up
  TCCR2A = (1 << WGM21);                                 // CTC mode
  TCCR2B = (1 << CS21);                                  // Prescaler = 8 (2 MHz clock)
  OCR2A = (2000000 / (CONTROLLER_TIMER_FAST_FREQ)) - 1;  // Compute compare match value
  TIMSK2 = (1 << OCIE2A);                                // Enable Timer2 Compare Match Interrupt
  interrupts();                                          // Enable interrupts

  //_fastHandler
}

ISR(TIMER2_COMPA_vect) {
  // This ISR triggers at 20 kHz
  CtrlTimer.handler();
}

void ControlTimer::handler() {
  _fastHandler();
  _currFastTicks++;
  if (_currFastTicks >= FAST_TICKS_PER_SLOW_TICK) {
    _slowHandler();
    _currFastTicks = 0U;
  }
}

ControllerTimer CtrlTimer;
