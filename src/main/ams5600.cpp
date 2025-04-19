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

Ams5600Encoder::Ams5600Encoder()
  : _adcSampleComplete(false),
    _gotFirstSample(false),
    //_goInterrupt(false),
    _absAngleQ8(0),
    _lastAbsAngleQ8(0),
    _immediateVelocityQ8(0),
    _notReadyToSampleCount(0),
    _accumulatedPositionRotQ8(0) {
}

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

/**
 * Initializes the Ams5600 encoder by setting up the ADC and optionally
 */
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

  // uint8_t statusReg = readAS5600Register(STATUS_REG) & 0x38;
  // uint8_t confReg = readAS5600Register(CONF_REG_LOW);
  // DIAG_INFO("Status reg: 0x%x, Conf reg: 0x%x", statusReg, confReg);

  reset();
}

/**
 * Reset the encoder state.
 */
void Ams5600Encoder::reset() {

  _adcSampleComplete = false;
  _gotFirstSample = false;
  //_goInterrupt = false;
  _absAngleQ8 = 0;
  _lastAbsAngleQ8 = 0;
  _immediateVelocityQ8 = 0;
  _notReadyToSampleCount = 0;
  _accumulatedPositionRotQ8 = 0;
}

/**
 * ADC interrupt handler. This function is called when the ADC conversion is complete. It reads the ADC value and
 * updates the encoder's absolute angle.
 */
ISR(ADC_vect) {
  Ams5600Encoder::instance().setAbsAngle(ADC);
}

/**
 * Initiates the next ADC conversion and increments the `_notReadyToSampleCount` metric if the ADC is still busy
 * performing the last conversion.
 */
void Ams5600Encoder::prepareSample() {
  if (!_adcSampleComplete) {
    _notReadyToSampleCount++;
  }
  // Start next conversion
  ADCSRA |= (1 << ADSC);
  _adcSampleComplete = false;
}

/**
 * Performs the application-level update of the encoder, designed to be called from a controller that operates at least
 * twice as fast as the maximum motor speed. Each update captures the current encoder absolute angle, computes the
 * immediate velocity, accumulates the absolute position, and updates the filtered velocity. A controller should call
 * this function after sufficient time has passed to allow the previous ADC conversion to complete, which was triggered
 * by the `prepareSample()` function.
 */
void Ams5600Encoder::update() {
  // Lock out the encoder update from doing anything meaningful until the first ADC sample has completed
  if (!_gotInterrupt) {
    return;
  }

  int16_t absAngleQ8 = getAbsAngle();

  // Compute the immediate sample velocity by simply subtracting the previous and current encoder angle. Because they
  // are signed 8-bit numbers, simple subtraction will always produce the correct positive or negative velocity because
  // of 2's compliment overflow intrinsic in the processor. Also Account for the first sample so that the velocity does
  // not appear artificially high if the initial encoder angle is not zero.
  _immediateVelocityQ8 = _gotFirstSample ? (absAngleQ8 - _lastAbsAngleQ8) : 0;

  // Simply accumulate the 2's compliment-computed velocity
  _accumulatedPositionRotQ8 += (int32_t)_immediateVelocityQ8;

  if (!_gotFirstSample) {
    DIAG_INFO("Initializing initial position: abs=%d, vel=%d, accum=%ld", absAngleQ8, _immediateVelocityQ8, _accumulatedPositionRotQ8);
  }
  _gotFirstSample = true;

  // Save the last sample to support the next velocity computation
  _lastAbsAngleQ8 = absAngleQ8;

  // Update a filtered view of the velocity
  _velocityBoxcar.add(_immediateVelocityQ8);
}
