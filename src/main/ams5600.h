#ifndef AMS5600_H
#define AMS5600_H

#include "Arduino.h"

class Ams5600Encoder {
public:

  void begin(uint8_t interruptPin);

  static Ams5600Encoder& instance();

  // Public for testing purposes
  uint16_t computeAbsAngle(uint16_t fatOnTimeTicks, uint16_t fatPeriodTicks);

private:

  Ams5600Encoder();

  static void rawIsrHandler();

  void isrHandler();

  void setupTimer1();

  uint8_t _interruptPin;

  uint16_t _absAngleQ12;

  uint16_t _fatOnTimeTicks;

  uint16_t _fatOnTimeStartTicks;

  uint16_t _fatOffTimeStartTicks;
};

uint16_t computeAbsPosition(uint16_t fatOnTimeTicks, uint16_t fatPeriodTicks);

#endif  // AMS5600_H