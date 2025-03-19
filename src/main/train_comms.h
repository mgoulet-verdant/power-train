#ifndef TRAIN_COMMS_H
#define TRAIN_COMMS_H

#include <CRC8.h>
#include "engine_controller.h"

class TrainComms {
public:
  TrainComms();
  void begin(uint32_t baud);

  void update();

  enum Direction {
    Forward = 0,
    Reverse = 1
  };

  typedef union {
    uint32_t value32;
    struct {
      uint8_t activateTrain : 1;
      uint8_t activateBell : 1;
      uint8_t activateHeadlight : 1;
      uint8_t triggerFrontCoupler : 1;
      uint8_t triggerRearCoupler : 1;
      uint8_t directionReverse : 1;
      uint8_t spareCtrl1 : 1;
      uint8_t spareCtrl2 : 1;
      uint8_t speed : 4;
      uint8_t acceleration : 4;
      uint8_t trace : 8;
      uint8_t spare;
    } bits;
  } Command_t;

  typedef union {
    uint8_t bytes[sizeof(Command_t)];
    struct {
      uint8_t header : 8;
      uint32_t commandValue32 : 32;
      uint8_t crc8 : 8;
    } fields;
  } Payload_t;

  inline Command_t getCommand();

private:

  const uint8_t MaxBytes = sizeof(Payload_t);
  const uint8_t HeaderByte = 0xEB;

  bool isAssembledDataValid();
  void processAssembledData();

  void checkChangedActivateBell(Command_t changed);
  void checkChangedActivateTrain(Command_t changed);
  void checkChangedActivateCouplers(Command_t changed);
  void checkChangedActivateHeadlight(Command_t changed);
  void checkChangedSpareCtrl1(Command_t changed);
  void checkChangedSpareCtrl2(Command_t changed);
  void checkChangedSpeedAccel(Command_t changed);
  void checkChangedTrace(Command_t command);

  uint8_t _currByte;
  Payload_t _assembled;
  Command_t _command;
  Command_t _lastCommand;
  CRC8 _crc8;
};

// Declare weak-linked functions that can be overridden by other modules
void trainCommsOnActivateBell() __attribute__((weak));
void trainCommsOnDeactivateBell() __attribute__((weak));
void trainCommsOnActivateTrain() __attribute__((weak));
void trainCommsOnDeactivateTrain() __attribute__((weak));
void trainCommsOnActivateHeadlight() __attribute__((weak));
void trainCommsOnDeactivateHeadlight() __attribute__((weak));
void trainCommsOnTriggerFrontCoupler() __attribute__((weak));
void trainCommsOnTriggerRearCoupler() __attribute__((weak));
void trainCommsOnSpeedAccelCommand(uint8_t speed, uint8_t accel, TrainComms::Direction direction) __attribute__((weak));
void trainCommsOnSpareCtrl1(uint8_t value) __attribute__((weak));
void trainCommsOnSpareCtrl2(uint8_t value) __attribute__((weak));
void trainCommsOnTrace(EngineController::Trace_t trace) __attribute__((weak));



extern TrainComms Comms;

#endif  // #define TRAIN_COMMS_H