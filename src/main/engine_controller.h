#ifndef ENGINE_CONTROLLER_H
#define ENGINE_CONTROLLER_H

#include "trajectory.h"

class EngineController {
public:
  typedef union {
    struct {
      uint16_t trajectoryPosition : 1;
      uint16_t trajectorySpeed : 1;
      uint16_t position : 1;
      uint16_t command : 1;
      uint16_t error : 1;
      uint16_t integrator : 1;
      uint16_t spare : 10;
    } bits;
    uint16_t value;
  } Trace_t;

  EngineController();
  void update();
  void requestEnable(int16_t speedQ4, uint16_t accelQ0);
  void requestDisable();
  bool isEnabled();
  void setTrace(Trace_t);

private:
  bool checkCommandRequest();
  void enableDrive();
  void disableDrive();
  void doPlot();

  Trajectory _trajectory;
  uint8_t _commandRequest;
  uint8_t _commandResponse;
  bool _enableRequest;
  bool _enableResponse;
  int16_t _speedRequestQ4;
  int16_t _speedResponseQ4;
  uint16_t _accelRequestQ0;
  uint16_t _accelResponseQ0;
  Trace_t _trace;
  uint32_t _tick;
};

#endif // ENGINE_CONTROLLER_H