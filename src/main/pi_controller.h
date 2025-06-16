#ifndef PI_CONTROLLER_H
#define PI_CONTROLLER_H

#include "Arduino.h"
#include "q.h"
#include "util.h"

#define MAKE_QPAIR(N, VALUE) Q##N(VALUE), N
#define MAKE_Q(N, VALUE) Q##N(VALUE)

struct Quple {
  constexpr Quple(int32_t c = 0, int qval = 0)
    : coeff(c),
      q(qval) {}
  // friend bool operator==(const Quple&, const Quple&) = default;
  int32_t coeff;
  int q;
};

// #define KPQ 8
// #define KP MAKE_Q(KQP, 0.01)

// #define KIQ 16
// #define KI MAKE_Q(KIQ, 0.001)

// #define KD Q8(0.01)

// #define OUTPUT_Q 8
// #define MAX_OUTPUT MAKE_Q(OUTPUT_Q, 1.0)
// #define MIN_OUTPUT MAKE_Q(OUTPUT_Q, -1.0)

// #if KPQ > KIQ
// #define KMAXQ KPQ
// #define NORMALIZE_P(pterm) (pterm)
// #define NORMALIZE_I(iterm) (iterm << (KPQ - KIQ))
// #else
// #define KMAXQ KIQ
// #define NORMALIZE_P(pterm) (pterm << (KIQ - KPQ))
// #define NORMALIZE_I(iterm) (iterm)
// #endif

// #if KMAXQ > OUTPUT_Q
// #define NORMALIZE_TERM_FOR_OUTPUT(term) (term >> (KMAXQ - OUTPUT_Q))
// #endif // KMAXQ <= OUTPUT_Q

constexpr int32_t KP = Q8(0.4);
constexpr int32_t KI = Q16(0.001);

constexpr int32_t getMaxTerm(int32_t coeff) {
  // return (1 << (31 - computeBits(coeff))) - 1;
  return (1L << (31 - computeBits(coeff))) - 1;
}

constexpr int32_t getMinTerm(int32_t coeff) {
  // return (1 << (31 - computeBits(coeff))) - 1;
  return (1L << (31 - computeBits(coeff))) * -1L;
}

constexpr int32_t MaxPTerm = getMaxTerm(KP);
constexpr int32_t MinPTerm = getMinTerm(KP);

// constexpr normalizePTerm(int32_t pterm) {
// }

class PiController {
public:
  PiController()
    : _error(0),
      _lastError(0),
      _integrator(0),
      _saturation(Saturation::None) {
    // static_assert(KP > 0, "KP must be positive");
    // static_assert(KI > 0, "KI must be positive");

    // static_assert(computeBits(KP) == 8);
    //  static_assert(KP == 128);
  }

  enum class Saturation { None, Positive, Negative };

  int32_t foo() const {
    return MinPTerm;
    // return computeBits(KP);
  }

  void reset() {
    _error = 0;
    _lastError = 0;
    _integrator = 0;
    _saturation = Saturation::None;
  }

  int32_t compute(int32_t setpoint, int32_t actual) {
    _error = setpoint - actual;

    switch (_saturation) {
    case Saturation::Positive:
      if (_error < 0) {
        _integrator += _error;
      }
      break;
    case Saturation::Negative:
      if (_error > 0) {
        _integrator += _error;
      }
      break;
    case Saturation::None:
      // No saturation, integrate normally
      _integrator += _error;
      break;
    }

    int32_t pTerm = KP * _error;
    // KP* _error;
    return 0;
  }
#if 0
    int32_t derivative = _error - _lastError;
    _lastError = _error;
    int32_t dTerm = KD * derivative;

    int32_t iTerm = KI * _integrator;

    int32_t output = pTerm + iTerm + dTerm;

    // Clamp output
    if (output > MAX_OUTPUT) {
      output = MAX_OUTPUT;
      _saturation = Saturation::Positive;
    } else if (output < MIN_OUTPUT) {
      output = MIN_OUTPUT;
      _saturation = Saturation::Negative;
    } else {
      _saturation = Saturation::None;
    }

    return output;
  }

  int32_t getKp() const { return 0; } // KP; }
  int32_t getKi() const { return KI; }
  int32_t getKd() const { return KD; }
  int32_t getMaxOutput() const { return MAX_OUTPUT; }
  int32_t getMinOutput() const { return MIN_OUTPUT; }

#endif // 0

  // private:
  int32_t _error;
  int32_t _lastError;
  int32_t _integrator;
  Saturation _saturation = Saturation::None;
};

#endif // PI_CONTROLLER_H