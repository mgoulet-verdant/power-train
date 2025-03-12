#ifndef ENGINE_CONTROLLER_H
#define ENGINE_CONTROLLER_H

#include "trajectory.h"

class EngineController {
public:
  EngineController();
  void update();
  void requestEnable(int16_t speedQ4, uint16_t accelQ0);
  void requestDisable();
  bool isEnabled();

private:
  bool checkEnabled();
  void enable();
  void disable();

  Trajectory _trajectory;
  bool _enableRequest;
  bool _enableResponse;
  int16_t _speedRequestQ4;
  int16_t _speedResponseQ4;
  uint16_t _accelRequestQ0;
  uint16_t _accelResponseQ0;
};

#endif  // ENGINE_CONTROLLER_H