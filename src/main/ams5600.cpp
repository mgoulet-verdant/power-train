#include <Wire.h>

#include "diag_lvl.h"
#define DIAG_LVL DIAG_LVL_INFO
#define DIAG_PREFIX "Ams5600Encoder: "
#define DIAG_BUFFER_MODE
#include "diag.h"

#include "ams5600.h"

#define AS5600_ADDRESS 0x36 // I2C address for AS5600
#define STATUS_REG 0xB
#define CONF_REG_LOW 0x8
#define CONF_REG_HI 0x7

uint8_t Ams5600Encoder::readAS5600Register(uint8_t reg) {
  Wire.beginTransmission(AS5600_ADDRESS);
  Wire.write(reg);
  Wire.endTransmission();

  Wire.requestFrom(AS5600_ADDRESS, 1);
  if (Wire.available()) {
    uint8_t val = Wire.read();
    // printf("Read I2C value 0x%x (%d)\n", val, val);
    return val;
  }
}
void Ams5600Encoder::writeAS5600Register(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(AS5600_ADDRESS);
  Wire.write(reg);
  Wire.write(value);
  Wire.endTransmission();
}

Ams5600Encoder::Ams5600Encoder()
  : _notReadyToSampleCount(0),
    _adcSampleComplete(false) {
}

void Ams5600Encoder::init() {
  // Set the pin to analog mode
  pinMode(A0, INPUT);

  // Select Vref = AVcc, select ADC0 (A0)
  ADMUX = (1 << REFS0);

  // Enable ADC, ADC interrupt, set prescaler to 128 (for 125kHz ADC clock)
  ADCSRA = (1 << ADEN) | // Enable the ADC
           (1 << ADIE) | // Enable the ADC interrupt
           //(1 << ADPS2) | (1 << ADPS1) | (0 << ADPS0) | // Set prescaler to 128 (125 KHz)
           (7 << ADPS0) | // Set prescaler to 128 (125 KHz)
           (0 << ADATE);  // Disable Auto Trigger

  Wire.begin();

  // TODO: Use I2C to configure in voltage mode, even though that is the default
  // writeAS5600Register(CONF_REG_LOW, 0xE0);
  // // writeAS5600Register(CONF_REG_LOW, 0xC0);
  // writeAS5600Register(CONF_REG_HI, 0x00);

  uint8_t statusReg = readAS5600Register(STATUS_REG) & 0x38;
  uint8_t confReg = readAS5600Register(CONF_REG_LOW);
  DIAG_INFO("Status reg: 0x%x, Conf reg: 0x%x", statusReg, confReg);
}

ISR(ADC_vect) {
  Ams5600Encoder::instance().setAbsAngle(ADC);
}

void Ams5600Encoder::prepareSample() {
  if (!_adcSampleComplete) {
    _notReadyToSampleCount++;
  }
  // Start next conversion
  ADCSRA |= (1 << ADSC);
  _adcSampleComplete = false;
}
