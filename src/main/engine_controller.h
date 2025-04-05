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
      uint16_t spare1 : 1;
      uint16_t spare2 : 1;

      uint16_t encoderTOn : 1;
      uint16_t encoderTOff : 1;
      uint16_t encoderAbsAngle : 1;
      uint16_t spare3 : 1;

      uint16_t spare4 : 4;
    } bits;
    uint16_t value;
  } Trace_t;

  EngineController();

  void init();
  void update();
  void requestRamp(int16_t speedRpsQ4, uint16_t accelRpspsQ4);
  void requestEnable();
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
  int16_t _speedRequestRpsQ4;
  int16_t _speedResponseRpsQ4;
  uint16_t _accelRequestRpspsQ4;
  uint16_t _accelResponseRpspsQ4;
  Trace_t _trace;
  uint32_t _tick;
};

#endif // ENGINE_CONTROLLER_H