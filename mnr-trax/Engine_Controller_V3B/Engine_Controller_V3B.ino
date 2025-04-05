//This the all inclusive Engine Controller as of 3/16/25
//This program was created for the ENGINE CONTROLLER usig an arduino nano
//Modified 3/15/25 to include sound busy
#include <JQ6500_Serial.h>
#include <SoftwareSerial.h>

//Motor pins
int ena = 5;
int in1 = 6;
int in2 = 7;
int stby = 12;
const byte PWM = 8;
int busy = A7;
uint8_t actualSpeed = 0;  //Start up speed
#define INVERSE_LOGIC false
SoftwareSerial mySwSerial(2, 9, INVERSE_LOGIC);  //Receive on pin D2, Xmit on pin D9

//uint8_t incomingByte = 0;  //engine
uint8_t targetSpeed = 0;
uint8_t i = 0;

uint8_t lastTargetSpeed = 0;
uint32_t runTimer = 0;
bool rampingDown = false;

uint8_t Header = 0;        //engine
uint8_t Address = 0;       //engine
uint8_t targetSpeed = 0;  //engine
uint8_t cmd3 = 0;          //engine


void setup() {
  Serial.begin(9600);
  mySwSerial.begin(9600);

  pinMode(ena, OUTPUT);
  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);

  pinMode(8, INPUT);
  pinMode(busy, INPUT);

  digitalWrite(stby, HIGH);

  uint8_t bite[4];
  bite[0] = 0x7E;
  bite[1] = 0x02;
  bite[2] = 0x0C;
  bite[3] = 0xEF;
  mySwSerial.write(bite, 4);
  delay(300);
}
uint32_t now = millis();
uint8_t commsBuffer[4];
uint8_t commsBufferPosition = 0;



void loop() {

  //Multi byte serial transfer

  if (!mySwSerial.available()) {
    return;
  }
  uint8_t incomingByte = mySwSerial.read();
  Serial.print("incomingByte1=");
  Serial.println(incomingByte, HEX);

  if (commsBufferPosition == 0 && incomingByte != 235) {
     Serial.print("dropping byte ");
    Serial.println(incomingByte);
    return;
  }
  commsBuffer[commsBufferPosition] = incomingByte;

   Serial.print("received byte ");
  Serial.print(incomingByte);
  Serial.print(" at position ");
  Serial.println(commsBufferPosition);

  commsBufferPosition++;

  if (commsBufferPosition >= 4) {
    //Serial.println("Got 4 bytes: Processing the packet:");
    for (int i = 0; i < 4; i++) {
      Serial.print("Got byte ");
      Serial.println(commsBuffer[i]);
    }
    commsBufferPosition = 0;  //Clear buffer

    if (commsBuffer[1] != 0x41) {
      //Serial.println("ignoring packet");
      return;
    }
    Header = commsBuffer[0];  // starts at 0
    Serial.print("Header = ");
    Serial.println(Header);
    Address = commsBuffer[1];  // starts at 0
    Serial.print("Address = ");
    Serial.println(Address,HEX);
    incomingByte = commsBuffer[2];  // starts at 0
    Serial.print("targetSpeed = ");
    Serial.println(targetSpeed, HEX);
    cmd3 = commsBuffer[3];  // starts at 0
    Serial.print("cmd3 = ");
    Serial.println(cmd3, HEX);
  }
  //while(1)

  //Single byte serial transfer



  if (mySwSerial.available() > 0) {  //Comm stack
    incomingByte = mySwSerial.read();
    // Serial.print(" incomingdata ");
    //Serial.println(incomingByte, HEX);
    uint8_t SpeedNibble = incomingByte & 0x0f;
    targetSpeed = (SpeedNibble * 5);  //Speed Knob setting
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
  if (targetSpeed != lastTargetSpeed) {  //train run time
    //Serial.print(F("targetSpeed changed to "));
    // Serial.println(targetSpeed, HEX);
    runTimer = now + 10000UL;
    // Serial.print("runTimer =");
    // Serial.println(runTimer, HEX);
    lastTargetSpeed = targetSpeed;
  }
  //crowbar enable
  if (now >= runTimer && targetSpeed != 0UL) {
    if (!rampingDown) {
      Serial.println(F("runTimer expired, shutting down train"));
      rampingDown = true;
    }
  }
  Serial.print("actualSpeed");
  Serial.println(actualSpeed, HEX);

  //trajectory generator
  if (actualSpeed < targetSpeed) {  //Ramping up
    if (busy < 50 && actualSpeed > 0x20) {
      uint8_t bite[4];
      bite[0] = 0x7E;
      bite[1] = 0x02;
      bite[2] = 0x0C;
      bite[3] = 0xEF;
      mySwSerial.write(bite, 4);
      delay(300);
      uint8_t byte[5];
      byte[0] = 0x7E;
      byte[1] = 0x03;
      byte[2] = 0x06;
      byte[3] = 0x10;  //Volume (30 is Max)
      byte[4] = 0xEF;
      mySwSerial.write(byte, 5);
      delay(300);  //minimun delay required
      uint8_t bytes[6];
      bytes[0] = 0x7E;
      bytes[1] = 0x04;
      bytes[2] = 0x03;
      bytes[3] = 0x00;
      bytes[4] = 0x01;  //Track sel
      bytes[5] = 0xEF;
      mySwSerial.write(bytes, 6);
      delay(100);
    }
    actualSpeed = (actualSpeed + 1);  //Accel ramp
    Serial.print(F("accel: actualSpeed ="));
    Serial.println(actualSpeed, HEX);
  } else if (actualSpeed > targetSpeed) {  //Ramping down
    if (busy < 50 && actualSpeed < 0x15) {
      uint8_t bite[4];
      bite[0] = 0x7E;
      bite[1] = 0x02;
      bite[2] = 0x0C;
      bite[3] = 0xEF;
      mySwSerial.write(bite, 4);
      delay(300);
      uint8_t byte[5];
      byte[0] = 0x7E;
      byte[1] = 0x03;
      byte[2] = 0x06;
      byte[3] = 0x10;  //Volume (30 is Max)
      byte[4] = 0xEF;
      mySwSerial.write(byte, 5);
      delay(300);  //minimun delay required
      uint8_t bytes[6];
      bytes[0] = 0x7E;
      bytes[1] = 0x04;
      bytes[2] = 0x03;
      bytes[3] = 0x00;
      bytes[4] = 0x02;  //Track sel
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

  // busy = analogRead(A7);
  // Serial.print("busy ");
  // Serial.println(busy, DEC);

  delay(10);
}
