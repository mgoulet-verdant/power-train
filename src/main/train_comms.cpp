#include <Arduino.h>

#include "train_comms.h"

#define DIAG_PREFIX "Comms: "
#define DIAG_LVL DIAG_LVL_DBG
#include "diag.h"

TrainComms::TrainComms()
  : _command(),
    _lastCommand() {}

void TrainComms::begin(uint32_t baud) {
  Serial.begin(baud);
  DIAG_INFO("Initializing train communications at %ld baud", baud);
  _command.value = 0;
  _lastCommand.value = 0;
}

void TrainComms::update() {
  if (!Serial.available()) {
    return;
  }

  // Always directly store whatever comes from the serial port as the Command_t value
  _command.value = Serial.read();

  // Capture bits that changed by comparing to the last-received command value using XOR
  Command_t changed;
  changed.value = _command.value ^ _lastCommand.value;
  DIAG_INFO("Updated command value: 0x%02X", _command);

  // If there are any changed values, check each possible one
  if (changed.value > 0) {
    DIAG_DEBUG("Changed command value: 0x%02X", changed);
    checkChangedActivateBell(changed);
    checkChangedActivateTrain(changed);
    checkChangedSpareCtrl1(changed);
    checkChangedSpareCtrl2(changed);
    checkChangedSpeed(changed);
    checkChangedDirection(changed);
  }

  // Store the current command as the last command value so a change can be detected again
  _lastCommand.value = _command.value;
}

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

void TrainComms::checkChangedSpeed(TrainComms::Command_t changed) {
  if (changed.bits.speed) {
    DIAG_INFO("Speed: %d", _command.bits.speed);
    trainCommsOnSpeedCommand(_command.bits.speed);
  }
}

void TrainComms::checkChangedDirection(TrainComms::Command_t changed) {
  if (changed.bits.directionRvs) {
    if (_command.bits.directionRvs) {
      DIAG_INFO("Reverse");
    } else {
      DIAG_INFO("Forward");
    }
    trainCommsOnDirection(_command.bits.directionRvs);
  }
}

// Stub weak-linked handlers
void trainCommsOnActivateBell() {}
void trainCommsOnDeactivateBell() {}
void trainCommsOnActivateTrain() {}
void trainCommsOnDeactivateTrain() {}
void trainCommsOnSpareCtrl1(uint8_t value) {}
void trainCommsOnSpareCtrl2(uint8_t value) {}
void trainCommsOnSpeedCommand(uint8_t speed) {}
void trainCommsOnDirection(uint8_t direction) {}

// Define a single instance
TrainComms Comms;