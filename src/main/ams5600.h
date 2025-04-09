#ifndef AMS5600_H
#define AMS5600_H

#include "Arduino.h"

class Ams5600Encoder {
public:
  static inline Ams5600Encoder& instance() {
    static Ams5600Encoder instance;
    return instance;
  }

  void init(uint8_t interruptPin);

  void initAnalogMode();

  void prepareSample();

  uint16_t getAbsAngle();

  // Public for testing purposes
  uint16_t computeAbsAngle(uint16_t fatOnTimeTicks, uint16_t fatPeriodTicks);

  struct WaveForm {
    uint16_t fatOnTimeTicks;
    uint16_t fatPeriodTimeTicks;
    uint16_t absAngleQ12;
  };

  inline void getWaveForm(WaveForm& waveForm) {
    noInterrupts();
    waveForm = _waveForm;
    interrupts();
  }

  // NOTE: Only public to support simulation
  inline WaveForm setWaveForm(const WaveForm& waveForm) {
    noInterrupts();
    _waveForm = waveForm;
    interrupts();
  }

  // private:
  Ams5600Encoder();

  static void rawIsrHandler();

  void isrHandler();

  void setupTimer1_Edge();
  void setupTimer1_ICP();

  uint8_t _interruptPin;

  uint16_t _absAngleQ12;

  uint16_t _fatOnTimeTicks;

  uint16_t _fatOnTimeStartTicks;

  uint16_t _fatOffTimeStartTicks;

  WaveForm _waveForm;
};

// extern Ams5600Encoder Ams5600;

#endif // AMS5600_H