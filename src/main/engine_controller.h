#ifndef ENGINE_CONTROLLER_H
#define ENGINE_CONTROLLER_H

#include "ams5600.h"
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
      uint16_t encoderAbsAngle : 1;
      uint16_t encoderPosition : 1;

      uint16_t encoderVelocity : 1;
      uint16_t spare1 : 3;

      uint16_t spare2 : 4;
    } bits;
    uint16_t value;
  } Trace_t;

  static inline EngineController& instance() {
    static EngineController instance;
    return instance;
  }

  void init(Ams5600Encoder& encoder);
  void prepareForUpdate();
  void update();
  void requestRamp(int16_t speedRpsQ4, uint16_t accelRpspsQ4);
  void requestEnable();
  void requestDisable();
  bool isEnabled();
  void setTrace(Trace_t);

  static void fastTickHandler(uint8_t tickPhase);
  static void slowTickHandler();

private:
  EngineController();
  bool checkCommandRequest();
  void enableDrive();
  void disableDrive();
  void doPlot();

  inline Ams5600Encoder& getEncoder() { return *p_encoder; }

  Trajectory _trajectory;
  Ams5600Encoder* p_encoder;

  uint16_t _fastTickCount;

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