#ifndef PI_CONTROLLER_H
#define PI_CONTROLLER_H

#include "Arduino.h"
#include "q.h"
#include "util.h"

#define DIAG_PREFIX "PI: "
#define DIAG_LVL DIAG_LVL_DEBUG
// #define DIAG_BUFFER_MODE
#include "diag.h"

template <int BASEQ, q_t KPQ, int32_t KP, q_t KIQ, int32_t KI, int32_t MIN_OUTPUT, int32_t MAX_OUTPUT>
class PiController {
public:
  PiController() {
    // static_assert(KP > 0, "KP must be positive");
    // static_assert(KI > 0, "KI must be positive");

    // static_assert(computeBits(KP) == 8);
    //  static_assert(KP == 128);
    DIAG_DEBUG("KP=%ld, KI=%ld", KpQuple.coeff, KiQuple.coeff);
    DIAG_DEBUG("MinPTermMultiplicand=%ld, MaxPTermMultiplicand=%ld", KpQuple.getMinMultiplicand(), KpQuple.getMaxMultiplicand());
    DIAG_DEBUG("MinITermMultiplicand=%ld, MaxITermMultiplicand=%ld", KiQuple.getMinMultiplicand(), KiQuple.getMaxMultiplicand());
    DIAG_DEBUG("MaxOutput=%ld, MinOutput=%ld", MAX_OUTPUT, MIN_OUTPUT);
  }

  enum class Saturation { None, Positive, Negative };

  // Helper function to clip a value between min and max
  static int32_t computeMaxSafeMultiplicand(int32_t value, int32_t min, int32_t max) {
    if (value > max) return max;
    if (value < min) return min;
    return value;
  }

  static int32_t safeAdd(int32_t a, int32_t b) {
    if (a > 0 && b > 0 && a > INT32_MAX - b) {
      return INT32_MAX; // Overflow
    }
    if (a < 0 && b < 0 && a < INT32_MIN - b) {
      return INT32_MIN; // Underflow
    }
    return a + b;
  }

  void reset() {
    _error = 0;
    _lastError = 0;
    _integrator = 0;
    _saturation = Saturation::None;
    _output = 0;
  }

  int32_t compute(int32_t setpoint, int32_t actual) {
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
    int32_t _output = outputBase;

    if (outputBase > MAX_OUTPUT) {
      _output = MAX_OUTPUT;
      _saturation = Saturation::Positive;
    } else if (outputBase < MIN_OUTPUT) {
      _output = MIN_OUTPUT;
      _saturation = Saturation::Negative;
    } else {
      _saturation = Saturation::None;
    }
    DIAG_DEBUG("output=%ld, outputBase=%ld, _output=%ld, sat=%d", output, outputBase, _output, _saturation);

    return _output;
  }

  int32_t getError() const { return _error; }
  int32_t getLastError() const { return _lastError; }
  int32_t getIntegrator() const { return _integrator; }
  Saturation getSaturation() const { return _saturation; }
  int32_t getOutput() const { return _output; }

private:
  static constexpr Quple KpQuple = Quple(KP, KPQ);
  static constexpr Quple KiQuple = Quple(KI, KIQ);

  // The base Q-value for the input data
  static constexpr Quple BaseQuple = Quple(Q0(1.0L), BASEQ);

  int32_t _error = 0;
  int32_t _lastError = 0;
  int32_t _integrator = 0;
  int32_t _output = 0;
  Saturation _saturation = Saturation::None;
};

#undef DIAG_PREFIX
#undef DIAG_LVL

#endif // PI_CONTROLLER_H