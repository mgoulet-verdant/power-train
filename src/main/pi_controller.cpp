#include "pi_controller.h"

PiController::PiController() {
  // static_assert(KP > 0, "KP must be positive");
  // static_assert(KI > 0, "KI must be positive");

  // static_assert(computeBits(KP) == 8);
  //  static_assert(KP == 128);
}

// Helper function to clip a value between min and max
static int32_t PiController::computeMaxSafeMultiplicand(int32_t value, int32_t min, int32_t max) {
  if (value > max) return max;
  if (value < min) return min;
  return value;
}

static int32_t PiController::safeAddI32(int32_t a, int32_t b) {
  if (a > 0 && b > 0 && a > INT32_MAX - b) {
    return INT32_MAX; // Overflow
  }
  if (a < 0 && b < 0 && a < INT32_MIN - b) {
    return INT32_MIN; // Underflow
  }
  return a + b;
}

int32_t PiController::foo() const {
  return MinPTermMultiplicand;
  // return computeBits(KP);
}

void PiController::reset() {
  _error = 0;
  _lastError = 0;
  _itermQ20 = 0;
  _saturation = Saturation::None;
}

int32_t PiController::compute(int32_t setpoint, int32_t actual) {
  _error = setpoint - actual;

  int32_t safePError = computeMaxSafeMultiplicand(_error, MinPTermMultiplicand, MaxPTermMultiplicand);
  int32_t pTermQ8 = KP * safePError;

  int32_t safeIError = computeMaxSafeMultiplicand(_error, MinITermMultiplicand, MaxITermMultiplicand);
  int32_t preAccumulatedITerm = KI * safeIError;

  switch (_saturation) {
  case Saturation::Positive:
    if (preAccumulatedITerm < 0) {
      _itermQ20 += preAccumulatedITerm; // Safe to assume integrator will drop, so regular add
    }
    break;
  case Saturation::Negative:
    if (preAccumulatedITerm > 0) {
      _itermQ20 += preAccumulatedITerm; // Safe to assume integrator will grow, so regular add
    }
    break;
  case Saturation::None:
    // No saturation, integrate normally
    _itermQ20 = safeAddI32(_itermQ20, preAccumulatedITerm);
    break;
  }

  int32_t itermQ8 = _itermQ20 >> IShiftRight; // Normalize to Q8

  int32_t outputQ8 = safeAddI32(pTermQ8, itermQ8);
  int32_t output = outputQ8 >> OutputShiftRight; // Normalize to Q0

  if (output > MaxOutput) {
    output = MaxOutput;
    _saturation = Saturation::Positive;
  } else if (output < MinOutput) {
    output = MinOutput;
    _saturation = Saturation::Negative;
  } else {
    _saturation = Saturation::None;
  }

  return output;
}