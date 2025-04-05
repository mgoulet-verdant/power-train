#include "Arduino.h"

class Bell {

public:
  Bell(int bellPin, bool activeHigh);

  void begin(uint16_t bellOnMs, uint16_t bellOffMs);

  void activate();

  void deactivate();

  void update();

private:
  uint8_t _bellPin;

  bool _activeHigh;

  uint16_t _bellOnTicks;

  uint16_t _bellOffTicks;

  uint16_t _bellTimer;

  bool _activated;

  bool _lastActivated;

  enum BellState {
    On,
    Off
  };

  void off();
  void on();

  BellState _bellState;
};