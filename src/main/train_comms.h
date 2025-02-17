#ifndef TRAIN_COMMS_H
#define TRAIN_COMMS_H

// Declare weak-linked functions that can be overridden by other modules
void trainCommsOnActivateBell() __attribute__((weak));
void trainCommsOnDeactivateBell() __attribute__((weak));
void trainCommsOnActivateTrain() __attribute__((weak));
void trainCommsOnDeactivateTrain() __attribute__((weak));
void trainCommsOnSpareCtrl1(uint8_t value) __attribute__((weak));
void trainCommsOnSpareCtrl2(uint8_t value) __attribute__((weak));
void trainCommsOnSpeedCommand(uint8_t speed) __attribute__((weak));
void trainCommsOnDirection(uint8_t direction) __attribute__((weak));

class TrainComms {
public:
  TrainComms();
  void begin(uint32_t baud);

  void update();

  inline uint8_t getCommand();

private:

  typedef union Command_t {
    uint8_t value;
    struct {
      uint8_t activateBell : 1;
      uint8_t activateTrain : 1;
      uint8_t spareCtrl1 : 1;
      uint8_t spareCtrl2 : 1;
      uint8_t speed : 3;
      uint8_t directionRvs : 1;
    } bits;
  };

  void checkChangedActivateBell(Command_t changed);
  void checkChangedActivateTrain(Command_t changed);
  void checkChangedSpareCtrl1(Command_t changed);
  void checkChangedSpareCtrl2(Command_t changed);
  void checkChangedSpeed(Command_t changed);
  void checkChangedDirection(Command_t changed);

  Command_t _command;
  Command_t _lastCommand;
};

extern TrainComms Comms;

#endif  // #define TRAIN_COMMS_H