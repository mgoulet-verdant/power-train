//This program is designed for the Control Station using Uno R4
//modified 2/8/25 9:50
//This test loop writes two characters that are also received by the monitor
// and displayed.

//Modified 3/31/25

int speedIn = 0;
//Motor pins
int Bin2_Ain2 = A5;
int Bin1_Ain1 = A4;

int incomingByte = 0;

void setup() {
  Serial.begin(9600);
  Serial1.begin(9600);

  pinMode(Bin1_Ain1, OUTPUT);
  pinMode(Bin2_Ain2, OUTPUT);

  pinMode(5, INPUT);
  pinMode(6, INPUT);
  pinMode(7, INPUT);
  pinMode(8, INPUT);

  pinMode(9, INPUT_PULLUP);
  pinMode(10, INPUT_PULLUP);
  pinMode(11, INPUT_PULLUP);
  pinMode(12, INPUT_PULLUP);
}
void loop() {

  digitalWrite(Bin1_Ain1, HIGH);  // on A1
  digitalWrite(Bin2_Ain2, LOW);   // on A0

  uint8_t bit7 = digitalRead(12);
  uint8_t bit6 = digitalRead(11);
  uint8_t bit5 = digitalRead(10);
  uint8_t bit4 = digitalRead(9);

  uint8_t bit3 = digitalRead(8);
  uint8_t bit2 = digitalRead(7);
  uint8_t bit1 = digitalRead(6);
  uint8_t bit0 = digitalRead(5);

  uint8_t Direction = bit3;
  // Serial.print("Direction ");
  //Serial.println(Direction, HEX);
  // collect the speed  bits
  uint8_t SpeedByte = (bit4) | (bit5 << 1) | (bit6 << 2) | (bit7 << 3);
  SpeedByte = ~SpeedByte;
  uint8_t Speed = SpeedByte & 0x0f;
  Serial.print("Speed ");
  Serial.println(Speed, HEX);
  //collect the Function bits
  uint8_t FuncByte = (bit0) | (bit1 << 1) | (bit2 << 2) | (bit3 << 3);
  uint8_t Functions = FuncByte & 0x0f;
  Serial.print("Functions ");
  Serial.println(Functions, HEX);


  uint8_t fullByte = (Speed | Functions << 4); 
  Serial.print("fullByte ");
  Serial.println(fullByte, HEX);
  Serial1.write(fullByte);

 //byte myData[4] = { 0xEB, 0x41, fullByte, 0x64 };
 // Serial1.write((uint8_t*)myData, (4));
 // while(1);
  delay(1000);
}