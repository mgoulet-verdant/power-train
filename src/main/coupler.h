#include "Arduino.h"

class Coupler {

public:
  Coupler(int couplerPin, bool activeHigh);

  void begin(uint16_t couplerOnMs, uint16_t couplerOffMs);

  void activate();

  void deactivate();

  void update();

private:
  uint8_t _couplerPin;

  bool _activeHigh;

  uint16_t _couplerOnTicks;

  uint16_t _couplerOffTicks;

  uint16_t _couplerTimer;

  bool _activated;

  bool _lastActivated;

  enum CouplerState { Ready, On, Off, Done };

  void off();
  void on();

  CouplerState _couplerState;
};