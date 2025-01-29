#define ENCODER_PWM_INPUT_PIN 2

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  attachInterrupt(digitalPinToInterrupt(ENCODER_PWM_INPUT_PIN), encoderInterruptHandler, CHANGE);

  // The AMS5600 runs at 115 Hz, and we are going to use TMR1 to sample that. We want the most resolution
  // possible without overflowing. Since we will use 2's compliment unsigned math, the sample frequency
  // needs to avoid overflow at double that frequency, so 230 Hz. The AVR chip has few prescaler options; so
  // 2 MHz is probably good:
  //
  // 2 MHz / 230 Hz = ~8700
  //
  // This means there will be 8700 clicks within every period (~4.3 ms) of the 230 Hz waveform. The TMR1
  // overflows at 65536, which is more than 7x overhead, which is plenty. Besides, the next step up is the
  // full 16 MHz clock, which is too fast.
  //
  // The AMS5600 is 12 bits, so our 8700 clicks is more than the 4096 bits it has to offer. This is right above
  // the Nyquist sampling rate of 8192 Hz (2 x 4096).
  //
  // Final conclusion: Set the TMR1 prescaler to the value 8 so that we have a 2 MHz clock rate

  noInterrupts();  // Disable global interrupts

  TCCR1A = 0;            // Normal mode, free-running
  TCCR1B = (1 << CS11);  // Prescaler = 8 => 2 MHz

  interrupts();  // Reenable global interrupts
}

void loop() {
  // put your main code here, to run repeatedly:
}

// Counters to track the beginning of an ON-time or OFF-time phase
uint16_t onTimeStartTicks = 0;
uint16_t offTimeStartTicks = 0;

// Tracks the last-computed on-time and off-time values
uint16_t onTimeTicks = 0;
uint16_t offTimeTicks = 0;

// This is the absolute position of the encoder at any time ranging from 0 to 4095
uint16_t encoderAbsPositionQ12 = 0;

void encoderInterruptHandler() {
  // Get the current timestamp ASAP
  uint16_t nowTicks = TCNT1;

  // Sample the pin so we can tell if it is a rising or falling edge
  int pinState = digitalRead(ENCODER_PWM_INPUT_PIN);

  if (pinState == LOW) {
    // Pin changed from HIGH -> LOW, so we have just captured an ON-time phase

    // Compute the last ON-time period
    onTimeTicks = nowTicks - onTimeStartTicks;

    // Set the beginning of the next OFF-time perod to "now"
    offTimeStartTicks = nowTicks;
  } else {
    // Pin changed from LOW -> HIGH, so we have just captured an OFF-time phase.
    // Now we can compute the duty cycle

    // Compute the last OFF-time period
    offTimeTicks = nowTicks - offTimeStartTicks;

    // Set the beginning of the next ON-time period to "now"
    onTimeStartTicks = nowTicks;

    // Max encoder period is ~9K clicks. We can eek out an extra 4 bits and still fit comfortably in 16-bits.
    // So convert to a Q18 numerator (16 + 2) and that will fit inside of 32 bits. Then when we divide by Q0,
    // we're left with a Q18 fraction. Since the encoder is only 12 bits (Q12), we can convert down an additional
    // 6 bits, so no we're left with a Q12 number, where 0 represents 0 degrees and 4095 represents 360 degrees.
    //
    // TODO: More work is needed here, the AMS5600 will never provide 0% or 100% duty, so we need to account for
    // an loss of 2 bit values! For now, this is OK, but it will be slightly inaccurate.


    uint32_t onTimeTicksQ18 = (uint32_t)onTimeTicks * (1UL << 18);
    uint32_t periodTicksQ0 = onTimeTicks + offTimeTicks;
    uint32_t positionQ18 = (onTimeTicksQ18 / periodTicksQ0);
    encoderAbsPositionQ12 = (positionQ18 + (1 << 5)) >> 6;
  }
}
