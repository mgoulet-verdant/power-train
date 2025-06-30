#define DIAG_PREFIX "PI: "
#define DIAG_LVL DIAG_LVL_INFO
// #define DIAG_BUFFER_MODE
#include "diag.h"

#include "pi_controller.h"

#if 1

PiController::PiController() {

  DIAG_INFO("KP=%ld, KI=%ld", KpQuple.coeff, KiQuple.coeff);
  DIAG_INFO("MinPTermMultiplicand=%ld, MaxPTermMultiplicand=%ld", KpQuple.getMinMultiplicand(), KpQuple.getMaxMultiplicand());
  DIAG_INFO("MinITermMultiplicand=%ld, MaxITermMultiplicand=%ld", KiQuple.getMinMultiplicand(), KiQuple.getMaxMultiplicand());
  DIAG_INFO("MaxOutput=%ld, MinOutput=%ld", MaxOutput, MinOutput);
}

void PiController::reset() {
  _error = 0;
  _lastError = 0;
  _integrator = 0;
  _saturation = Saturation::None;
  _output = 0;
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

int32_t PiController::compute(int32_t setpoint, int32_t actual) {
  _error = setpoint - actual;

  DIAG_DEBUG("setpoint=%ld, actual=%ld, error=%ld", setpoint, actual, _error);

  int32_t pTerm = KpQuple.computeSafeTerm(_error);

  DIAG_DEBUG("pTerm=%ld", pTerm);

  int32_t rawITerm = KiQuple.computeSafeTerm(_error);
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
  DIAG_DEBUG("preAccumulatedITerm=%ld, _integrator=%ld, sat=%d", preAccumulatedITerm, _integrator, _saturation);

  int32_t output = ZeroQuple.normalize(KpQuple, safeAdd(pTerm, _integrator));
  int32_t outputBase = ZeroQuple.normalize(BaseQuple, output);
  _output = outputBase;

  if (outputBase > MaxOutput) {
    _output = MaxOutput;
    _saturation = Saturation::Positive;
  } else if (outputBase < MinOutput) {
    _output = MinOutput;
    _saturation = Saturation::Negative;
  } else {
    _saturation = Saturation::None;
  }
  DIAG_DEBUG("output=%ld, outputBase=%ld, _output=%ld, sat=%d", output, outputBase, _output, _saturation);

  return _output;
}

#endif // 0