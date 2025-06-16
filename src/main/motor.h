#ifndef MOTOR_H
#define MOTOR_H

#include "Arduino.h"

class Motor {
public:
  Motor(uint8_t enablePin, uint8_t in1Pin, uint8_t in2Pin);
  void init();
  void setDuty(int16_t dutyQ8);
  inline int16_t getDuty() { return _dutyQ8; }

private:
  uint8_t _pwmPin;
  uint8_t _in1Pin;
  uint8_t _in2Pin;
  int16_t _dutyQ8;
};

#endif // MOTOR_H