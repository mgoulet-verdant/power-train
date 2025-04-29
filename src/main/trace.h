#ifndef TRACE_H
#define TRACE_H

typedef union {
  struct {
    uint16_t trajectoryPosition : 1;
    uint16_t trajectorySpeed : 1;
    uint16_t position : 1;
    uint16_t command : 1;

    uint16_t error : 1;
    uint16_t integrator : 1;
    uint16_t encoderAbsAngle : 1;
    uint16_t encoderPosition : 1;

    uint16_t encoderVelocity : 1;
    uint16_t spare1 : 3;

    uint16_t spare2 : 4;
  } bits;
  uint16_t value;
} Trace_t;

#endif // TRACE_H