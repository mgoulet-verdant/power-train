#ifndef ENGINE_CONTROLLER_H
#define ENGINE_CONTROLLER_H

#include "ams5600.h"
#include "motor.h"
#include "trace.h"
#include "trajectory.h"

class EngineController {
public:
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
  inline Trajectory& getTrajectory() { return _trajectory; }
  inline Motor& getMotor() { return _motor; }

  Trajectory _trajectory;
  Ams5600Encoder* p_encoder;
  Motor _motor;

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