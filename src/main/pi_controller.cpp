#define DIAG_PREFIX "PI: "
#define DIAG_LVL DIAG_LVL_DEBUG
// #define DIAG_BUFFER_MODE
#include "diag.h"

#include "pi_controller.h"

PiController::PiController() {
  // static_assert(KP > 0, "KP must be positive");
  // static_assert(KI > 0, "KI must be positive");

  // static_assert(computeBits(KP) == 8);
  //  static_assert(KP == 128);
  DIAG_DEBUG("KP=%ld, KI=%ld", KpQuple.coeff, KiQuple.coeff);
  DIAG_DEBUG("MinPTermMultiplicand=%ld, MaxPTermMultiplicand=%ld", KpQuple.getMinMultiplicand(), KpQuple.getMaxMultiplicand());
  DIAG_DEBUG("MinITermMultiplicand=%ld, MaxITermMultiplicand=%ld", KiQuple.getMinMultiplicand(), KiQuple.getMaxMultiplicand());
  DIAG_DEBUG("MaxOutput=%ld, MinOutput=%ld", MaxOutput, MinOutput);
}

// Helper function to clip a value between min and max
int32_t PiController::computeMaxSafeMultiplicand(int32_t value, int32_t min, int32_t max) {
  if (value > max) return max;
  if (value < min) return min;
  return value;
}

int32_t PiController::safeAdd(int32_t a, int32_t b) {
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
  _integrator = 0;
  _saturation = Saturation::None;
}

int32_t PiController::compute(int32_t setpoint, int32_t actual) {
  _error = setpoint - actual;

  DIAG_DEBUG("setpoint=%ld, actual=%ld, error=%ld", setpoint, actual, _error);

  int32_t pTerm = KpQuple.computeSafeTerm(_error);

  DIAG_DEBUG("pTerm=%ld", pTerm);

  int32_t rawITerm = KiQuple.computeSafeTerm(_error);

  int32_t rawITerm2 = KiQuple.coeff * _error;

  int32_t preAccumulatedITerm = KpQuple.normalize(KiQuple, rawITerm);

  switch (_saturation) {
  case Saturation::Positive:
    if (preAccumulatedITerm < 0) {
      _integrator += preAccumulatedITerm; // Safe to assume integrator will drop, so regular add
    }
    break;
  case Saturation::Negative:
    if (preAccumulatedITerm > 0) {
      _integrator += preAccumulatedITerm; // Safe to assume integrator will grow, so regular add
    }
    break;
  case Saturation::None:
    // No saturation, integrate normally
    _integrator = safeAdd(_integrator, preAccumulatedITerm);
    break;
  }

  // int32_t normalizedITerm = KpQuple.normalize(KiQuple, _integrator);
  DIAG_DEBUG("rawITerm=%ld, rawITerm2=%ld, KI=%ld, maxmult=%ld, preAccumulatedITerm=%ld, _integrator=%ld, sat=%d",
             rawITerm,
             rawITerm2,
             KiQuple.coeff,
             KiQuple.getMaxMultiplicand(),
             preAccumulatedITerm,
             _integrator,
             _saturation);

  Quple zeroQuple(1, 0);
  int32_t output = zeroQuple.normalize(KpQuple, safeAdd(pTerm, _integrator));
  int32_t outputBase = zeroQuple.normalize(BaseQuple, output);
  int32_t outputBaseCapped = outputBase;

  if (outputBase > MaxOutput) {
    outputBaseCapped = MaxOutput;
    _saturation = Saturation::Positive;
  } else if (outputBase < MinOutput) {
    outputBaseCapped = MinOutput;
    _saturation = Saturation::Negative;
  } else {
    _saturation = Saturation::None;
  }
  DIAG_DEBUG("output=%ld, outputBase=%ld, outputBaseCapped=%ld, sat=%d", output, outputBase, outputBaseCapped, _saturation);

  return outputBaseCapped;
}