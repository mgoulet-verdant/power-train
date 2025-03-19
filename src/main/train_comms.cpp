#include <Arduino.h>

#include "train_comms.h"

#define DIAG_PREFIX "Comms: "
#define DIAG_LVL DIAG_LVL_DBG
#include "diag.h"

TrainComms::TrainComms()
  : _currByte(0),
    _assembled(),
    _command(),
    _lastCommand(),
    _crc8() {}

void TrainComms::begin(uint32_t baud) {
  Serial.begin(baud);
  //DIAG_INFO("Initializing train communications at %ld baud", baud);
  //simplePrintf(F("Initializing train communications at %x baud \n"), 0x1234);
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

  DIAG_DEBUG("assembled: header=0x%02X, value=0x%08lX, crc8=0x%02X",
             _assembled.fields.header, _assembled.fields.commandValue32, _assembled.fields.crc8);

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

  // Capture bits that changed by comparing to the last-received command value using XOR
  Command_t changed;
  changed.value32 = _command.value32 ^ _lastCommand.value32;
  DIAG_INFO("Updated command value: 0x%04lX, changed: 0x%04lX", _command, changed);

  // If there are any changed values, check each possible one
  if (changed.value32 > 0) {
    DIAG_DEBUG("Changed command value: 0x%04lX", changed);
    checkChangedActivateBell(changed);
    checkChangedActivateTrain(changed);
    checkChangedActivateCouplers(changed);
    checkChangedActivateHeadlight(changed);
    checkChangedSpeedAccel(changed);
    checkChangedSpareCtrl1(changed);
    checkChangedSpareCtrl2(changed);
    checkChangedTrace(changed);
  }

  // Store the current command as the last command value so a change can be detected again
  _lastCommand.value32 = _command.value32;
}


// If here, then either a good header was just received or another byte after header was received

void TrainComms::checkChangedActivateBell(TrainComms::Command_t changed) {
  if (changed.bits.activateBell) {
    if (_command.bits.activateBell) {
      DIAG_INFO("Activating bell");
      trainCommsOnActivateBell();
    } else {
      DIAG_INFO("Deactivating bell");
      trainCommsOnDeactivateBell();
    }
  }
}

void TrainComms::checkChangedActivateTrain(TrainComms::Command_t changed) {
  if (changed.bits.activateTrain) {
    if (_command.bits.activateTrain) {
      DIAG_INFO("Activating train");
      trainCommsOnActivateTrain();
    } else {
      DIAG_INFO("Deactivating train");
      trainCommsOnDeactivateTrain();
    }
  }
}

void TrainComms::checkChangedActivateHeadlight(TrainComms::Command_t changed) {
  if (changed.bits.activateHeadlight) {
    if (_command.bits.activateHeadlight) {
      DIAG_INFO("Activating Headlight");
      trainCommsOnActivateHeadlight();
    } else {
      DIAG_INFO("Deactivating Headlight");
      trainCommsOnDeactivateHeadlight();
    }
  }
}

void TrainComms::checkChangedActivateCouplers(TrainComms::Command_t changed) {
  if (changed.bits.triggerFrontCoupler) {
    if (_command.bits.triggerFrontCoupler) {
      DIAG_INFO("Triggering front coupler");
      trainCommsOnTriggerFrontCoupler();
    } else {
      DIAG_INFO("Reset trigger front coupler");
    }
  }
  if (changed.bits.triggerRearCoupler) {
    if (_command.bits.triggerRearCoupler) {
      DIAG_INFO("Triggering rear coupler");
      trainCommsOnTriggerRearCoupler();
    } else {
      DIAG_INFO("Reset trigger rear coupler");
    }
  }
}

void TrainComms::checkChangedSpareCtrl1(TrainComms::Command_t changed) {
  if (changed.bits.spareCtrl1) {
    DIAG_INFO("SpareCtrl1: %d", _command.bits.spareCtrl1);
    trainCommsOnSpareCtrl1(_command.bits.spareCtrl1);
  }
}

void TrainComms::checkChangedSpareCtrl2(TrainComms::Command_t changed) {
  if (changed.bits.spareCtrl2) {
    DIAG_INFO("SpareCtrl2: %d", _command.bits.spareCtrl2);
    trainCommsOnSpareCtrl2(_command.bits.spareCtrl2);
  }
}

void TrainComms::checkChangedSpeedAccel(TrainComms::Command_t changed) {
  if (changed.bits.speed || changed.bits.acceleration || changed.bits.directionReverse) {
    DIAG_INFO("Speed: %d, accel: %d, direction: %s", _command.bits.speed, _command.bits.acceleration, _command.bits.directionReverse == Forward ? "fwd" : "rvs");
    trainCommsOnSpeedAccelCommand(_command.bits.speed, _command.bits.acceleration, (Direction)_command.bits.directionReverse);
  }
}

void TrainComms::checkChangedTrace(TrainComms::Command_t changed) {
  if (changed.bits.trace) {
    DIAG_INFO("Trace: 0x%02X", _command.bits.trace);
    EngineController::Trace_t trace;
    trace.value = changed.bits.trace;
    trainCommsOnTrace(trace);
  }
}

// Stub weak-linked handlers
void trainCommsOnActivateBell() {}
void trainCommsOnDeactivateBell() {}
void trainCommsOnActivateTrain() {}
void trainCommsOnDeactivateTrain() {}
void trainCommsOnActivateHeadlight() {}
void trainCommsOnDeactivateHeadlight() {}
void trainCommsOnTriggerFrontCoupler() {}
void trainCommsOnTriggerRearCoupler() {}
void trainCommsOnSpeedAccelCommand(uint8_t speed, uint8_t accel, TrainComms::Direction direction) {}
void trainCommsOnSpareCtrl1(uint8_t value) {}
void trainCommsOnSpareCtrl2(uint8_t value) {}
void trainCommsOnTrace(EngineController::Trace_t trace) {};

// Define a single instance
TrainComms Comms;