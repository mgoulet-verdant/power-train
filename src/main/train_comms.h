#ifndef TRAIN_COMMS_H
#define TRAIN_COMMS_H

#include "engine_controller.h"
#include <CRC8.h>

class TrainComms {
public:
  TrainComms();
  void begin(uint32_t baud);

  void update();

  enum Direction { Forward = 0, Reverse = 1 };

  enum CommandType {
    CtrlCommand = 0,
    RampCommand = 1,
    OpenLoop = 2,
    Spare2 = 3,
  };

  typedef union {
    uint32_t value32;
    struct {
      uint32_t commandType : 2; // See CommandType enum
      uint32_t spare1 : 6;
      uint32_t spare2 : 8;
      uint32_t spare3 : 8;
      uint32_t spare4 : 8;
    } bits;
  } GenericCommand_t;

  typedef union {
    uint32_t value32;
    struct {
      uint8_t commandType : 2; // See CommandType enum
      uint8_t activateTrain : 1;
      uint8_t activateBell : 1;
      uint8_t activateHeadlight : 1;
      uint8_t triggerFrontCoupler : 1;
      uint8_t triggerRearCoupler : 1;
      uint8_t openLoopDirection : 1;
      uint8_t openLoopMotorCommand : 8;
      uint8_t spare3 : 7;
      uint8_t spare4 : 8;
      // uint8_t trace : 16;
    } bits;
    struct {
      uint16_t commandBits;
      uint16_t trace;
    } words;
  } CtrlCommand_t;

  typedef union {
    uint32_t value32;
    struct {
      uint16_t commandType : 2;   // See CommandType enum
      uint16_t accelRpspsQ4 : 14; // Accel in Q4 rot/sec, range [-512, 511.9375]
      uint16_t speedRpsQ4 : 16;   // Speed in Q4 rot/sec, range [-2048, 2047.9375]
    } bits;
  } RampCommand_t;

  typedef union {
    uint32_t value32;
    struct {
      uint8_t commandType : 2; // See CommandType enum
      uint8_t openLoopEnabled : 1;
      uint8_t openLoopDirection : 1; // 0 = forward, 1 = reverse
      uint8_t spare1 : 4;            // Spare bits
      uint8_t openLoopMotorCommand : 8;
      uint8_t spare2 : 8; // Spare bits
      uint8_t spare3 : 8;
    } bits;
  } OpenLoopCommand_t;

  typedef union {
    uint32_t value32;
    GenericCommand_t generic;
    CtrlCommand_t ctrlCommand;
    RampCommand_t rampCommand;
    OpenLoopCommand_t openLoopCommand;
  } Command_t;

  typedef union {
    uint8_t bytes[sizeof(Command_t) + 2];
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

  void checkChangedActivateBell(CtrlCommand_t changed);
  void checkChangedActivateTrain(CtrlCommand_t changed);
  void checkChangedActivateCouplers(CtrlCommand_t changed);
  void checkChangedActivateHeadlight(CtrlCommand_t changed);
  void checkChangedTrace(CtrlCommand_t command);

  void checkChangedSpeedAccel(RampCommand_t changed);

  void checkChangedOpenLoop(OpenLoopCommand_t changed);

  uint8_t _currByte;
  Payload_t _assembled;
  Command_t _command;
  Command_t _lastControlCommand;
  Command_t _lastRampCommand;
  Command_t _lastOpenLoopCommand;
  CRC8 _crc8;
};

// Declare weak-linked functions that can be overridden by other modules
void trainCommsOnActivateBell() __attribute__((weak));
void trainCommsOnDeactivateBell() __attribute__((weak));
void trainCommsOnActivateTrain() __attribute__((weak));
void trainCommsOnDeactivateTrain() __attribute__((weak));
void trainCommsOnActivateHeadlight() __attribute__((weak));
void trainCommsOnDeactivateHeadlight() __attribute__((weak));
void trainCommsOnTriggerFrontCoupler(bool enable) __attribute__((weak));
void trainCommsOnTriggerRearCoupler(bool enable) __attribute__((weak));
void trainCommsOnTrace(Trace_t trace) __attribute__((weak));
void trainCommsOnSpeedAccelCommand(int16_t speedRpsQ4, int16_t accelRpspsQ4) __attribute__((weak));

extern TrainComms Comms;

#endif // #define TRAIN_COMMS_H