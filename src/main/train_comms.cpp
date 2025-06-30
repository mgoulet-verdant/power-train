#include <Arduino.h>

#include "train_comms.h"

#define DIAG_PREFIX "Comms: "
#define DIAG_LVL DIAG_LVL_DEBUG
#include "diag.h"

TrainComms::TrainComms()
  : _currByte(0),
    _assembled(),
    _command(),
    _lastControlCommand(),
    _lastRampCommand(),
    _crc8() {
}

void TrainComms::begin(uint32_t baud) {
  Serial.begin(baud);
  // DIAG_INFO("Initializing train communications at %ld baud", baud);
  // simplePrintf(F("Initializing train communications at %x baud \n"), 0x1234);
}

void TrainComms::update() {
  if (!Serial.available()) {
    return;
  }

  // TODO: Add support for timeout
  // uint16_t nowTicks = CtrlTimer.ticks();
  // int16_t deltaTicks = (int16_t)(nowTicks - _lastTicks);
  // if (deltaTicks > StreamTimeoutTicks) {
  //   _currByte = 0U;
  // }

  uint8_t incomingByte = Serial.read();

  DIAG_DEBUG("Received: 0x%02X, currByte=%d", incomingByte, _currByte);

  if (_currByte >= MaxBytes) {
    _currByte = 0U;
  }

  if (_currByte == 0) {
    _crc8.restart();
  }

  _assembled.bytes[_currByte] = incomingByte;

  DIAG_DEBUG(
      "assembled: header=0x%02X, value=0x%08lX, crc8=0x%02X", _assembled.fields.header, _assembled.fields.commandValue32, _assembled.fields.crc8);

  if (_currByte == 0) {
    if (incomingByte != HeaderByte) {
      DIAG_DEBUG("Dropping 0x%02X", incomingByte);
      return;
    }
    DIAG_DEBUG("Got header");
  }
  _currByte++;

  if (_currByte >= MaxBytes) {
    if (isAssembledDataValid()) {
      processAssembledData();
    } else {
      DIAG_ERROR("Dropping invalid packet");
    }
  } else {
    _crc8.add(incomingByte);
  }
}

bool TrainComms::isAssembledDataValid() {
  uint8_t crc = _crc8.calc();

  DIAG_DEBUG("calculated crc = 0x%02X (%d)", crc, crc);
  return crc == _assembled.fields.crc8;
}

void TrainComms::processAssembledData() {
  _command.value32 = _assembled.fields.commandValue32;

  CommandType commandType = (CommandType)_command.generic.bits.commandType;

  // Capture bits that changed by comparing to the last-received command value using XOR
  Command_t changed;
  Command_t lastCommand;

  switch (commandType) {
  case CommandType::CtrlCommand:
    lastCommand = _lastControlCommand;
    break;
  case CommandType::RampCommand:
    lastCommand = _lastRampCommand;
    break;
  case OpenLoop:
    lastCommand = _lastControlCommand;
    break;
  default:
    DIAG_ERROR("Unknown command type: %d", commandType);
    return;
  }

  changed.value32 = (_command.value32 ^ lastCommand.value32) & ~(0x00000003UL); // Ignore the command type bits
  DIAG_INFO("Updated command value: 0x%04lX, changed: 0x%04lX", _command, changed);

  // If there are any changed values, check each possible one
  if (changed.value32 > 0) {
    switch (commandType) {
    case CommandType::CtrlCommand: {
      DIAG_DEBUG("Changed control value: 0x%04lX", changed);
      checkChangedActivateBell(changed.ctrlCommand);
      checkChangedActivateTrain(changed.ctrlCommand);
      checkChangedActivateCouplers(changed.ctrlCommand);
      checkChangedActivateHeadlight(changed.ctrlCommand);
      checkChangedTrace(changed.ctrlCommand);
      // Store the current command as the last control command value so a change can be detected again
      _lastControlCommand.value32 = _command.value32;
      break;
    }
    case CommandType::RampCommand: {
      DIAG_DEBUG("Changed ramp value: 0x%04lX", changed);
      checkChangedSpeedAccel(changed.rampCommand);
      // Store the current command as the last ramp command value so a change can be detected again
      _lastRampCommand.value32 = _command.value32;
      break;
    }
    case CommandType::OpenLoop: {
      DIAG_DEBUG("Changed open loop value: 0x%04lX", changed);
      checkChangedOpenLoop(changed.openLoopCommand);
      _lastOpenLoopCommand.value32 = _command.value32;
      break;
    }
    default:
      // Impossible; already checked
      DIAG_ERROR("Unknown command type: %d", _command.generic.bits.commandType);
      break;
    }
  }
}

// If here, then either a good header was just received or another byte after header was received

void TrainComms::checkChangedActivateBell(TrainComms::CtrlCommand_t changed) {
  if (changed.bits.activateBell) {
    if (_command.ctrlCommand.bits.activateBell) {
      DIAG_INFO("Activating bell");
      trainCommsOnActivateBell();
    } else {
      DIAG_INFO("Deactivating bell");
      trainCommsOnDeactivateBell();
    }
  }
}

void TrainComms::checkChangedActivateTrain(TrainComms::CtrlCommand_t changed) {
  if (changed.bits.activateTrain) {
    if (_command.ctrlCommand.bits.activateTrain) {
      DIAG_INFO("Activating train");
      trainCommsOnActivateTrain();
    } else {
      DIAG_INFO("Deactivating train");
      trainCommsOnDeactivateTrain();
    }
  }
}

void TrainComms::checkChangedActivateHeadlight(TrainComms::CtrlCommand_t changed) {
  if (changed.bits.activateHeadlight) {
    if (_command.ctrlCommand.bits.activateHeadlight) {
      DIAG_INFO("Activating Headlight");
      trainCommsOnActivateHeadlight();
    } else {
      DIAG_INFO("Deactivating Headlight");
      trainCommsOnDeactivateHeadlight();
    }
  }
}

void TrainComms::checkChangedActivateCouplers(TrainComms::CtrlCommand_t changed) {
  if (changed.bits.triggerFrontCoupler) {
    if (_command.ctrlCommand.bits.triggerFrontCoupler) {
      DIAG_INFO("Triggering front coupler");
      trainCommsOnTriggerFrontCoupler(true);
    } else {
      DIAG_INFO("Reset trigger front coupler");
      trainCommsOnTriggerFrontCoupler(false);
    }
  }
  if (changed.bits.triggerRearCoupler) {
    if (_command.ctrlCommand.bits.triggerRearCoupler) {
      DIAG_INFO("Triggering rear coupler");
      trainCommsOnTriggerRearCoupler(true);
    } else {
      DIAG_INFO("Reset trigger rear coupler");
      trainCommsOnTriggerRearCoupler(false);
    }
  }
}

void TrainComms::checkChangedSpeedAccel(TrainComms::RampCommand_t changed) {
  DIAG_INFO("changed.bits=%ld, changed.bits.accel=%d, changed.bits.speed=%d", changed.value32, changed.bits.accelRpspsQ4, changed.bits.speedRpsQ4);
  if (changed.bits.accelRpspsQ4 || changed.bits.speedRpsQ4) {
    DIAG_INFO("Speed: 0x%x, accel: 0x%x", _command.rampCommand.bits.speedRpsQ4, _command.rampCommand.bits.accelRpspsQ4);
    trainCommsOnSpeedAccelCommand((int16_t)_command.rampCommand.bits.speedRpsQ4, (int16_t)_command.rampCommand.bits.accelRpspsQ4);
  }
}

void TrainComms::checkChangedOpenLoop(TrainComms::OpenLoopCommand_t changed) {
  if (changed.bits.openLoopEnabled || changed.bits.openLoopMotorCommand || changed.bits.openLoopDirection) {
    if (_command.openLoopCommand.bits.openLoopEnabled) {
      int direction = _command.openLoopCommand.bits.openLoopDirection;
      int16_t motorCommand = (int16_t)_command.openLoopCommand.bits.openLoopMotorCommand;
      DIAG_INFO("Enabling open loop mode: direction=%d, speed=%d", direction, motorCommand);
      if (_command.openLoopCommand.bits.openLoopDirection) {
        motorCommand = -motorCommand; // Reverse direction if the bit is set
      }
      EngineController::instance().enableOpenLoop(motorCommand);
    } else {
      DIAG_INFO("Disabling open loop mode");
      EngineController::instance().disableOpenLoop();
    }
  }
}

void TrainComms::checkChangedTrace(TrainComms::CtrlCommand_t changed) {
  if (changed.words.trace) {
    DIAG_INFO("Trace: 0x%02X", _command.ctrlCommand.words.trace);
    Trace_t trace;
    trace.value = _command.ctrlCommand.words.trace;
    trainCommsOnTrace(trace);
  }
}

// Stub weak-linked handlers
void trainCommsOnActivateBell() {
}
void trainCommsOnDeactivateBell() {
}
void trainCommsOnActivateTrain() {
}
void trainCommsOnDeactivateTrain() {
}
void trainCommsOnActivateHeadlight() {
}
void trainCommsOnDeactivateHeadlight() {
}
void trainCommsOnTriggerFrontCoupler(bool enable) {
}
void trainCommsOnTriggerRearCoupler(bool enable) {
}
void trainCommsOnSpeedAccelCommand(int16_t speedRpsQ4, int16_t accelRpspsQ4) {
}
void trainCommsOnTrace(Trace_t trace) {};

// Define a single instance
TrainComms Comms;