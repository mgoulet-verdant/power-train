#ifndef ENGINE_CONTROLLER_H
#define ENGINE_CONTROLLER_H

#include "trajectory.h"

class EngineController {
public:

  typedef union {
    struct {
      uint8_t trajectory : 1;
      uint8_t position : 1;
      uint8_t command : 1;
      uint8_t error : 1;
      uint8_t integrator : 1;
      uint8_t spare : 3;
    } bits;
    uint8_t value;
  } Trace_t;


  EngineController();
  void update();
  void requestEnable(int16_t speedQ4, uint16_t accelQ0);
  void requestDisable();
  bool isEnabled();
  void setTrace(Trace_t);

    private : bool checkEnabled();
  void enable();
  void disable();

  Trajectory _trajectory;
  bool _enableRequest;
  bool _enableResponse;
  int16_t _speedRequestQ4;
  int16_t _speedResponseQ4;
  uint16_t _accelRequestQ0;
  uint16_t _accelResponseQ0;
  Trace_t _trace;
};

#endif  // ENGINE_CONTROLLER_H