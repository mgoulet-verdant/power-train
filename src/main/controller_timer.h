#ifndef CONTROLLER_TIMER_H
#define CONTROLLER_TIMER_H

#include <Arduino.h>

#define CONTROLLER_TIMER_FAST_FREQ 20000U;
#define CONTROLLER_TIMER_SLOW_FREQ 2000U;


typedef void (*ControllerTimerHandler_t)();

class ControllerTimer {

public:

  ControllerTimer();

  void begin(ControllerTimerHandler_t fastHandler, ControllerTimerHandler_t slowHandler);

  void handler(void);

  bool slowTriggered();

  uint8_t _currFastTicks;


  ControllerTimerHandler_t _fastHandler;
  ControllerTimerHandler_t _slowHandler;
};

extern ControllerTimer CtrlTimer;

#endif CONTROLLER_TIMER_H