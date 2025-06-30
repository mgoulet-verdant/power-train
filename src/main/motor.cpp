#include "motor.h"

#define DIAG_PREFIX "Motor: "
#define DIAG_LVL DIAG_LVL_INFO
#define DIAG_BUFFER_MODE
#include "diag.h"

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

/**
 * Sets the duty cycle and direction of the motor.
 *
 * @param dutyQ8 The duty cycle in Q8 format. Positive values for forward,
 * negative for reverse. The value is clamped to the range [-255, 255]. A value
 * of 0 stops the motor while leaving it enabled.
 */
void Motor::setDuty(int16_t dutyQ8) {
  _dutyQ8 = dutyQ8;
  int16_t absDuty = abs(dutyQ8);
  if (absDuty > 255) {
    absDuty = 255;
  }
  if (dutyQ8 > 0) {
    DIAG_DEBUG("Setting direction: %d/%d = HIGH/LOW", _in1Pin, _in2Pin);
    digitalWrite(_in1Pin, HIGH);
    digitalWrite(_in2Pin, LOW);
  } else {
    DIAG_DEBUG("Setting direction: %d/%d = LOW/HIGH", _in1Pin, _in2Pin);
    digitalWrite(_in1Pin, LOW);
    digitalWrite(_in2Pin, HIGH);
  }

  digitalWrite(4, HIGH); // Enable the motor driver

  DIAG_DEBUG("Set motor duty: %d on pin %d", absDuty, _pwmPin);
  analogWrite(_pwmPin, absDuty);
}