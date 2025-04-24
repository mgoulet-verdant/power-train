#include "motor.h"

Motor::Motor(uint8_t pwmPin, uint8_t in1Pin, uint8_t in2Pin)
  : _pwmPin(pwmPin),
    _in1Pin(in1Pin),
    _in2Pin(in2Pin) {
}

void Motor::init() {
  pinMode(_pwmPin, OUTPUT);
  pinMode(_in1Pin, OUTPUT);
  pinMode(_in2Pin, OUTPUT);

  digitalWrite(_pwmPin, LOW);
  digitalWrite(_in1Pin, LOW);
  digitalWrite(_in2Pin, LOW);
}

void Motor::setDuty(int16_t dutyQ8) {
  _dutyQ8 = dutyQ8;
  int16_t absDuty = abs(dutyQ8);
  if (absDuty > 255) {
    absDuty = 255;
  }
  if (dutyQ8 > 0) {
    digitalWrite(_in1Pin, HIGH);
    digitalWrite(_in2Pin, LOW);
  } else {
    digitalWrite(_in1Pin, LOW);
    digitalWrite(_in2Pin, HIGH);
  }
  analogWrite(_pwmPin, absDuty);
}