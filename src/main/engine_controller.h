#ifndef ENGINE_CONTROLLER_H
#define ENGINE_CONTROLLER_H

class EngineController {
public:
  EngineController();

  bool isEnabled();
  bool requestEnabled(bool enabled);
  void update();

private:
  void enable();
  void disable();

  Trajectory _trajectory;
  bool _enableRequest;
  bool _enableResponse;
};

#endif  // ENGINE_CONTROLLER_H