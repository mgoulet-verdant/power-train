#ifndef CONTROLLER_TIMER_H
#define CONTROLLER_TIMER_H

#include <Arduino.h>

#define CONTROLLER_TIMER_TARGET_FAST_FREQ 10240U
#define CONTROLLER_TIMER_TARGET_SLOW_FREQ 1024U

#define MS_TO_TICKS(ms) ((ms) * (CONTROLLER_TIMER_TARGET_SLOW_FREQ / 1000U))


typedef void (*ControllerTimerHandler_t)();

class ControllerTimer {

public:

  ControllerTimer();

  void begin(ControllerTimerHandler_t fastHandler, ControllerTimerHandler_t slowHandler);

  inline uint16_t ticks() {
    noInterrupts();
    uint16_t copySlowTicks = _slowTicks;
    interrupts();
    return copySlowTicks;
  }

  bool schedule(uint16_t& timer, uint16_t delayTicks);

  void wait(uint16_t& timer, uint16_t delayTicks);

  void initTimer(uint16_t& timer, uint16_t delayTicks);

  bool slowTriggered();

  void handler();

  bool isExpired(uint16_t nextTicks);

  uint8_t _currFastTicks;
  uint32_t _fastHandlerRequest;
  uint32_t _fastHandlerResponse;
  uint16_t _slowTicks;


  ControllerTimerHandler_t _fastHandler;
  ControllerTimerHandler_t _slowHandler;
};

extern ControllerTimer CtrlTimer;

#endif CONTROLLER_TIMER_H