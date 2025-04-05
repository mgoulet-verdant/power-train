//This the all inclusive Engine Controller as of 3/16/25
//This program was created for the ENGINE CONTROLLER usig an arduino nano
//Modified 3/15/25 to include sound busy
#include <JQ6500_Serial.h>
#include <SoftwareSerial.h>
#include <Wire.h>
#define AS5600_ADDRESS 0x36  // I2C address for AS5600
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
    //printf("Read I2C value 0x%x (%d)\n", val, val);
    return val;
  }
}
void writeAS5600Register(uint8_t reg, uint8_t value) {
  Wire.beginTransmission(AS5600_ADDRESS);
  Wire.write(reg);
  Wire.write(value);
  Wire.endTransmission();
}
//Motor pins
int ena = 5;
int in1 = 6;
int in2 = 7;
int stby = 12;  //currently hard wired
const byte PWM = 8;
uint8_t busy = A7;
uint8_t actualSpeed = 10;  //Start up speed
#define INVERSE_LOGIC false
SoftwareSerial mySwSerial(2, 9, INVERSE_LOGIC);

uint8_t incomingByte;  //engine
uint8_t targetSpeed = 0;
uint8_t i = 0;

uint8_t lastTargetSpeed = 0;
uint32_t runTimer = 0;
bool rampingDown = false;

void setup() {
  Serial.begin(9600);
  mySwSerial.begin(9600);
  // mySwSerial1.begin(9600);
  Wire.begin();
  writeAS5600Register(CONF_REG_LOW, 0xE0);
  //writeAS5600Register(CONF_REG_LOW, 0xC0);
  writeAS5600Register(CONF_REG_HI, 0x00);

  pinMode(ena, OUTPUT);
  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(A0, OUTPUT);  //tone1`
  pinMode(A1, OUTPUT);  //tone2
  pinMode(A2, OUTPUT);  //tone3
  pinMode(A3, OUTPUT);  //tone4
  pinMode(8, INPUT);
  pinMode(busy, INPUT);

  digitalWrite(A0, LOW);
  digitalWrite(A1, LOW);
  digitalWrite(A2, LOW);
  digitalWrite(A3, LOW);
  digitalWrite(stby, HIGH);
}
void loop() {

  uint32_t now = millis();

  if (mySwSerial.available() > 0) {  //Comm stack
    incomingByte = mySwSerial.read();
    Serial.print(" incomingdata ");
    Serial.println(incomingByte, HEX);
    uint8_t SpeedNibble = incomingByte & 0x0f;
    targetSpeed = (SpeedNibble * 5);  //Speed Knob setting

    Serial.print(" targetSpeed =  ");
    Serial.println(targetSpeed, HEX);
  }
  //crowbar
  if (targetSpeed == 0) {
    runTimer = now;  //reset timer
    if (rampingDown == true) {
      rampingDown = false;
      Serial.println(F("reset rampingDown"));
    }
  }
  //crowbar reset
  if (rampingDown == true) {  //this a flag
    //overide target speed because runtimer expired
    targetSpeed = 0U;
    if (actualSpeed > 0) {
      Serial.println(F("forcing rampingDown"));
    }
  }
  //speed change det
  if (targetSpeed != lastTargetSpeed) {
    Serial.print(F("targetSpeed changed to "));
    Serial.println(targetSpeed, HEX);

    runTimer = now + 120000UL;  // run time
    lastTargetSpeed = targetSpeed;
  }
  //crowbar enable
  if (now >= runTimer && targetSpeed != 0UL) {
    if (!rampingDown) {
      Serial.println(F("runTimer expired, shutting down train"));
      rampingDown = true;
    }
  }
  //trajectory generator
  if (actualSpeed < targetSpeed) {

    Serial.print(" actualSpeed ");
    Serial.println(actualSpeed, HEX);


    if (busy < 10) {
      uint8_t bite[4];
      bite[0] = 0x7E;
      bite[1] = 0x02;
      bite[2] = 0x0C;  //clear
      bite[3] = 0xEF;
      mySwSerial.write(bite, 4);
      delay(1000);

      uint8_t byte[5];
      byte[0] = 0x7E;
      byte[1] = 0x03;
      byte[2] = 0x06;
      byte[3] = 0x10;  //volume
      byte[4] = 0xEF;
      mySwSerial.write(byte, 5);
      delay(1000);

      uint8_t bytes[6];
      bytes[0] = 0x7E;
      bytes[1] = 0x04;
      bytes[2] = 0x03;
      bytes[3] = 0x00;
      bytes[4] = 0x01;  //Track sel
      bytes[5] = 0xEF;
      mySwSerial.write(bytes, 6);
      delay(1000);
    }
    actualSpeed = (actualSpeed + 1);  //Accel ramp
    Serial.print(F("accel: actualSpeed ="));
    Serial.println(actualSpeed, HEX);

  } else if (actualSpeed > targetSpeed) {
    if (busy < 50) {
      uint8_t bite[4];
      bite[0] = 0x7E;
      bite[1] = 0x02;
      bite[2] = 0x0C;
      bite[3] = 0xEF;
      mySwSerial.write(bite, 4);
      delay(100);
      uint8_t byte[5];
      byte[0] = 0x7E;
      byte[1] = 0x03;
      byte[2] = 0x06;
      byte[3] = 0x30;  //Volume (30 is Max)
      byte[4] = 0xEF;
      mySwSerial.write(byte, 5);
      delay(100);
      uint8_t bytes[6];
      bytes[0] = 0x7E;
      bytes[1] = 0x04;
      bytes[2] = 0x03;
      bytes[3] = 0x00;
      bytes[4] = 0x03;  //Track sel
      bytes[5] = 0xEF;
      mySwSerial.write(bytes, 6);
      delay(100);
    }
    actualSpeed = (actualSpeed - 1);  //Deccel ramp
    Serial.print("decel: actualSpeed =");
    Serial.println(actualSpeed, HEX);
  }

  // speed controller
  analogWrite(ena, actualSpeed);  //actualSpeed

  uint8_t DirectionNibble = incomingByte & 0x80;
  uint8_t Direction = (DirectionNibble >> 7);
  if (Direction > 0) {
    digitalWrite(in2, HIGH);  // Direction set
    digitalWrite(in1, LOW);
  }
  if (Direction < 1) {
    digitalWrite(in1, HIGH);  // Direction set
    digitalWrite(in2, LOW);
  }
  uint8_t FunctionsNib = incomingByte & 0x70;
  uint8_t Functions = (FunctionsNib >> 4);

  busy = analogRead(A7);
  Serial.print("busy ");
  Serial.println(busy, DEC);

  // if (Functions == 0x01) {
  //   if (busy < 10) {
  //     digitalWrite(A0, HIGH);
  //     delay(300);
  //     digitalWrite(A0, LOW);
  //   }
  // }
  // if (Functions == 0x02) {
  //   if (busy < 10) {
  //     digitalWrite(A1, HIGH);
  //     delay(1000);
  //     digitalWrite(A1, LOW);
  //   }
  // }
  // if (Functions == 0x03) {
  //   if (busy < 10) {
  //     digitalWrite(A2, HIGH);
  //     delay(1000);
  //     digitalWrite(A2, LOW);
  //   }
  // }
  // if (Functions == 0x04) {
  //   if (busy < 10) {
  //     digitalWrite(A3, HIGH);
  //     delay(300);
  //     digitalWrite(A3, LOW);
  //   }
  // }
  // uint8_t statusReg = readAS5600Register(STATUS_REG) & 0x38;
  // uint8_t confReg = readAS5600Register(CONF_REG_LOW);


  delay(1000);
}
