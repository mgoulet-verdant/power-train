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

  constexpr int32_t getMaxMultiplicand() { return (1L << (31 - computeBits(coeff))) - 1; }

  constexpr int32_t getMinMultiplicand() { return (1L << (31 - computeBits(coeff))) * -1L; }

  int32_t normalize(const Quple& thatQuple, int32_t thatValue) const {
    if (q >= thatQuple.q) {
      return thatValue << (q - thatQuple.q);
    }
    int shift = thatQuple.q - q;
    int32_t rounding = (1L << (shift - 1));
    return thatValue = (thatValue + rounding) >> shift;
  }

  int32_t computeSafeMultiplicand(int32_t value) const {
    if (value > getMaxMultiplicand()) return getMaxMultiplicand();
    if (value < getMinMultiplicand()) return getMinMultiplicand();
    return value;
  }

  // int32_t computeSafeTerm(int32_t value) const { return (computeSafeMultiplicand(coeff * value) + (1 << (baseQ - 1)) >> baseQ); }
  int32_t computeSafeTerm(int32_t value) const { return computeSafeMultiplicand(value) * coeff; }
  // int32_t computeSafeTerm(int32_t value) const { return coeff * value; }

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

constexpr int Qbase = 8;
constexpr Quple KpQuple(Q8(0.04), 8);
constexpr Quple KiQuple(Q20(0.03), 20);
constexpr Quple BaseQuple(Q8(1.0L), 8);

constexpr int32_t KP = Q8(0.04);
constexpr int32_t KI = Q20(0.00001);
constexpr int IShiftRight = 12;     // KI is Q20, so we need to shift right by 20 - 8 = 12 bits to normalize to Q8
constexpr int OutputShiftRight = 8; // Output is Q8, so we need to shift right by 8 bits to normalize to Q8
constexpr int32_t MaxOutput = Q8(1.0L) - 1;
constexpr int32_t MinOutput = Q8(-1.0L) + 1;

constexpr int32_t getMaxTerm(int32_t coeff) {
  return (1L << (31 - computeBits(coeff))) - 1;
}

constexpr int32_t getMinTerm(int32_t coeff) {
  return (1L << (31 - computeBits(coeff))) * -1L;
}

constexpr int32_t MaxPTermMultiplicand = getMaxTerm(KP);
constexpr int32_t MinPTermMultiplicand = getMinTerm(KP);
constexpr int32_t MaxITermMultiplicand = getMaxTerm(KI);
constexpr int32_t MinITermMultiplicand = getMinTerm(KI);

class PiController {
public:
  PiController();

  enum class Saturation { None, Positive, Negative };

  // Helper function to clip a value between min and max
  static int32_t computeMaxSafeMultiplicand(int32_t value, int32_t min, int32_t max);

  static int32_t safeAdd(int32_t a, int32_t b);

  int32_t foo() const;

  void reset();

  int32_t compute(int32_t setpoint, int32_t actual);

  // private:
  int32_t _error = 0;
  int32_t _lastError = 0;
  int32_t _integrator = 0;
  Saturation _saturation = Saturation::None;
};

#endif // PI_CONTROLLER_H