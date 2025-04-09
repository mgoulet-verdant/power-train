#include <Wire.h>

#include "diag_lvl.h"
#define DIAG_LVL DIAG_LVL_INFO
#define DIAG_PREFIX "Ams5600Encoder: "
#define DIAG_BUFFER_MODE
#include "diag.h"

#include "ams5600.h"

// TMR1@16MHz, AMS@920Hz => ~17400 ticks per ams pulse, so Q15 is needed to hold that (i.e. 16384 < Q15 < 32768)
const uint32_t periodAmsTicks = 4095UL;

// AMS emits 128 clocks before and after the 4095 clocks for the data, so 4351 clocks per AMS period, in AMS ticks
// See https://look.ams-osram.com/m/7059eac7531a86fd/original/AS5600-DS000365.pdf
const uint32_t fatPeriodAmsTicks = 128UL + 128UL + periodAmsTicks;

// Conversion factor from "fat" pulses to regular pulses is 4095 over the "fat" 4351
const uint32_t pulseFactorQ17 = (periodAmsTicks << 17) / fatPeriodAmsTicks;

#define AS5600_ADDRESS 0x36 // I2C address for AS5600
#define STATUS_REG 0xB
#define CONF_REG_LOW 0x8
#define CONF_REG_HI 0x7

uint8_t readAS5600Register(uint8_t reg) {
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
void writeAS5600Register(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(AS5600_ADDRESS);
  Wire.write(reg);
  Wire.write(value);
  Wire.endTransmission();
}

Ams5600Encoder::Ams5600Encoder() : _interruptPin(0), _fatOnTimeTicks(0), _fatOnTimeStartTicks(0), _fatOffTimeStartTicks(0), _waveForm() {}

void Ams5600Encoder::initAnalogMode() {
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

  // Set Auto Trigger Source to Free Running mode
  // ADCSRB = 0;

  // Start first conversion
  // ADCSRA |= (1 << ADSC);
}

volatile uint16_t adcResult = 0;
volatile bool adcDone = false;
volatile uint16_t adcCount = 0;
volatile uint16_t adcNotDoneInTime = 0;

ISR(ADC_vect) {
  adcResult = ADC;
  adcDone = true;

  adcCount++;
}

void Ams5600Encoder::prepareSample() {
  if (!adcDone) {
    adcNotDoneInTime++;
  }
  // Start next conversion
  ADCSRA |= (1 << ADSC);
  adcDone = false;
}

uint16_t Ams5600Encoder::getAbsAngle() { return adcResult; }

int isrCounter = 0;
int timer1Value = 0;
// void myIsrHandler() {

//   isrCounter++;
// }

void Ams5600Encoder::init(uint8_t interruptPin) {
  DIAG_INFO("Initializing interrupt pin %d", interruptPin);

  Wire.begin();
  writeAS5600Register(CONF_REG_LOW, 0xE0);
  // writeAS5600Register(CONF_REG_LOW, 0xC0);
  writeAS5600Register(CONF_REG_HI, 0x00);

  delay(100);
  uint8_t statusReg = readAS5600Register(STATUS_REG) & 0x38;
  uint8_t confReg = readAS5600Register(CONF_REG_LOW);
  DIAG_INFO("Status reg: 0x%x, Conf reg: 0x%x", statusReg, confReg);

  _interruptPin = 3; // interruptPin;

  // setupTimer1_Edge();
  setupTimer1_ICP();

  // attachInterrupt(digitalPinToInterrupt(_interruptPin), myIsrHandler, CHANGE);
  // attachInterrupt(digitalPinToInterrupt(_interruptPin), Ams5600Encoder::rawIsrHandler, CHANGE);
}

void Ams5600Encoder::setupTimer1_Edge() {

  // Configure pin D8 (ICP1) as input
  pinMode(8, INPUT);
  pinMode(3, INPUT);

  // The AMS5600 runs at 920 Hz. If the timer1 is allowed to run at 16 MHz, this provides about 17400
  // timer ticks per AMS tick, which does not overflow and provides great resolution.

  noInterrupts(); // Disable global interrupts while configuring the HW

  TCCR1A = 0;           // Normal mode, free-running
  TCCR1B = (1 << CS10); // Prescaler = 1 => 16 MHz
  TCNT1 = 0;            // Reset Timer1 Counter

  interrupts(); // Reenable global interrupts
}

void Ams5600Encoder::setupTimer1_ICP() {
  // The AMS5600 runs at 920 Hz. If the timer1 is allowed to run at 16 MHz, this provides about 17400
  // timer ticks per AMS tick, which does not overflow and provides great resolution.

  // Configure pin D8 (ICP1) as input
  pinMode(8, INPUT);

  noInterrupts(); // Disable global interrupts while configuring the HW

  TCCR1A = 0;            // Normal mode, free-running
  TCCR1B =               //(1 << ICNC1) | // Enable Input Capture Noise Canceler
      (1 << ICES1) |     // Capture on rising edge (set to 0 for falling edge)
      (1 << CS10);       // Prescaler = 1 => 16 MHz
                         //(1 << CS10);       // Prescaler = 8 => 2 MHz
  TIMSK1 = (1 << ICIE1); // Enable Input Capture interrupt
  TCNT1 = 0;             // Reset Timer1 Counter

  interrupts(); // Reenable global interrupts
}

uint16_t risingEdgeTime = 0;
uint16_t fallingEdgeTime = 0;
uint16_t lastTimer1Value = 0;

// ISR for Timer1 Input Capture
ISR(TIMER1_CAPT_vect) {

  static bool isRisingEdge = true;
  timer1Value = ICR1; // Read the captured value from the Input Capture Register
  uint16_t delta = timer1Value - lastTimer1Value;
  lastTimer1Value = timer1Value;
  // TCNT1 = 0;          // Reset Timer1 Counter

  if (isRisingEdge) {
    risingEdgeTime = delta;  // Store the time of the rising edge
    TCCR1B &= ~(1 << ICES1); // Switch to capture on falling edge
  } else {
    fallingEdgeTime = delta; // Store the time of the falling edge
    TCCR1B |= (1 << ICES1);  // Switch back to capture on rising edge
  }

  isRisingEdge = !isRisingEdge; // Toggle the edge detection state

  //  captureFlag = true;   // Set the flag to indicate a capture event
  isrCounter++;
}

void Ams5600Encoder::rawIsrHandler() { instance().isrHandler(); }

int mjgflag = 0;

void Ams5600Encoder::isrHandler() {

  // Get the current timestamp ASAP
  uint16_t nowTicks = TCNT1;
  isrCounter++;
  // uint16_t nowTicsUs = micros();

  // Sample the pin so we can tell if it is a rising or falling edge
  int pinState = digitalRead(_interruptPin);

  if (pinState == LOW) {
    // Pin changed from HIGH -> LOW, so we have just captured an ON-time phase

    // Compute the last ON-time period
    _fatOnTimeTicks = nowTicks - _fatOnTimeStartTicks;

    // Set the beginning of the next OFF-time perod to "now"
    _fatOffTimeStartTicks = nowTicks;
  } else {
    // Pin changed from LOW -> HIGH, so we have just captured an OFF-time phase.
    // Now we can compute the duty cycle

    // Compute the last OFF-time period
    uint16_t fatOffTimeTicks = nowTicks - _fatOffTimeStartTicks;
    uint16_t fatPeriodTicks = _fatOnTimeTicks + fatOffTimeTicks;

    //_absAngleQ12 = computeAbsAngle(_fatOnTimeTicks, fatPeriodTicks);

    // setWaveForm({_fatOnTimeTicks, fatPeriodTicks, _absAngleQ12});

    // Set the beginning of the next ON-time period to "now"
    _fatOnTimeStartTicks = nowTicks;
  }
}

uint16_t Ams5600Encoder::computeAbsAngle(uint16_t fatOnTimeTicks, uint16_t fatPeriodTicks) {
  // Convert the "fat" period into scaled-normal period by multiplying by the pulse-factor.
  // Since the period can fit in Q15, the most we can scale up is by Q17 and still fit in a u32
  // (15 + 17 == 32)
  const uint32_t truePeriodTicksQ17 = fatPeriodTicks * pulseFactorQ17;

  // Convert the period into Q0 ticks (with rounding) to allow subtracting to compute the width of the "fat"
  const uint32_t truePeriodTicks = (truePeriodTicksQ17 + (1UL << 16)) >> 17;

  // The "fat" is 1/2 of the difference in "fat" period minus the "true" period; again, each "true" pulse
  // from the AMS is surrounded by 128 bits of "fat". For computing the true on-time, only half of the "fat" is needed
  const uint32_t fatTicks = (fatPeriodTicks - truePeriodTicks + 1UL) >> 1;

  // Compute the "true" on-time by subtracting the "fat" from the "fat" on-time
  const uint32_t trueOnTimeTicks = fatOnTimeTicks - fatTicks;

  // Shift up the true on-time by 5 bits to squeak out as much resolution as possible; on-time can take up 15 bits
  // adding another 5 gets us to 20 bits, then this will be multipled by 4095, which is another 12 bits, which
  // adds up to 32 bits total.
  const uint32_t trueOnTimeTicksQ5 = trueOnTimeTicks << 5;

  // Absolute position is the "true" on-time multiplied by 4095 and then divided by the "true" period. This tells
  // how many AMS 4095-th chunks there are in our measured period, with all the "fat" removed.
  // Bring back down to Q0 to produce a pure AMS position in 12-bits.
  const uint32_t absPositionAmsQ12 = (((trueOnTimeTicksQ5 * 4095U) / truePeriodTicks) + (1 << 4)) >> 5;

  DIAG_DEBUG2("****************************************");
  DIAG_DEBUG2("Angle for %u/%u ", fatOnTimeTicks, fatPeriodTicks);
  DIAG_DEBUG2("****************************************");
  DIAG_DEBUG2("pulseFactorQ17     = %lu", pulseFactorQ17);
  DIAG_DEBUG2("truePeriodTicksQ17 = %lu", truePeriodTicksQ17);
  DIAG_DEBUG2("truePeriodTicks    = %lu", truePeriodTicks);
  DIAG_DEBUG2("fatTicks           = %lu", fatTicks);
  DIAG_DEBUG2("onTimeTicks        = %lu", trueOnTimeTicks);
  DIAG_DEBUG2("absPositionAmsQ12  = %lu", absPositionAmsQ12);

  // Clip the resulting value by 12-bits so it cannot possibly give more than that amount of range
  return (uint16_t)(absPositionAmsQ12 & 0xFFF);
}

// Ams5600Encoder Ams5600;
