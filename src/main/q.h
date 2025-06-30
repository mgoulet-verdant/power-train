#ifndef Q_H
#define Q_H

/**
 * Computes the number of bits required to represent a given integer value, for example, the value 32767 requires 15
 * bits, and 32768 requires 16 bites. Negative numbers are processed based on their magnitude, hence sign-extended 1's
 * do not count.
 */
constexpr int computeBits(int32_t value) {
  return (value < 0x2UL)          ? 1
         : (value < 0x4UL)        ? 2
         : (value < 0x8UL)        ? 3
         : (value < 0x10UL)       ? 4
         : (value < 0x20UL)       ? 5
         : (value < 0x40UL)       ? 6
         : (value < 0x80UL)       ? 7
         : (value < 0x100UL)      ? 8
         : (value < 0x200UL)      ? 9
         : (value < 0x400UL)      ? 10
         : (value < 0x800UL)      ? 11
         : (value < 0x1000UL)     ? 12
         : (value < 0x2000UL)     ? 13
         : (value < 0x4000UL)     ? 14
         : (value < 0x8000UL)     ? 15
         : (value < 0x10000UL)    ? 16
         : (value < 0x20000UL)    ? 17
         : (value < 0x40000UL)    ? 18
         : (value < 0x80000UL)    ? 19
         : (value < 0x100000UL)   ? 20
         : (value < 0x200000UL)   ? 21
         : (value < 0x400000UL)   ? 22
         : (value < 0x800000UL)   ? 23
         : (value < 0x1000000UL)  ? 24
         : (value < 0x2000000UL)  ? 25
         : (value < 0x4000000UL)  ? 26
         : (value < 0x8000000UL)  ? 27
         : (value < 0x10000000UL) ? 28
         : (value < 0x20000000UL) ? 29
         : (value < 0x40000000UL) ? 30
         : (value < 0x80000000UL) ? 31
                                  : 32;
}

#define QPAIR(QVAL, VALUE) QVAL, Q##QVAL(VALUE)

typedef int8_t q_t;
struct Quple {
  constexpr Quple(int32_t c = 0, q_t qval = 0)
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

  int32_t computeSafeTerm(int32_t value) const { return computeSafeMultiplicand(value) * coeff; }

  int32_t coeff;
  int q;
};

static constexpr Quple ZeroQuple(1, 0);

#define Q0(x) ((int32_t)((x)))
#define Q1(x) ((int32_t)((x) * 0x2UL))
#define Q2(x) ((int32_t)((x) * 0x4UL))
#define Q3(x) ((int32_t)((x) * 0x8UL))
#define Q4(x) ((int32_t)((x) * 0x10UL))
#define Q5(x) ((int32_t)((x) * 0x20UL))
#define Q6(x) ((int32_t)((x) * 0x40UL))
#define Q7(x) ((int32_t)((x) * 0x80UL))
#define Q8(x) ((int32_t)((x) * 0x100UL))
#define Q9(x) ((int32_t)((x) * 0x200UL))
#define Q10(x) ((int32_t)((x) * 0x400UL))
#define Q11(x) ((int32_t)((x) * 0x800UL))
#define Q12(x) ((int32_t)((x) * 0x1000UL))
#define Q13(x) ((int32_t)((x) * 0x2000UL))
#define Q14(x) ((int32_t)((x) * 0x4000UL))
#define Q15(x) ((int32_t)((x) * 0x8000UL))
#define Q16(x) ((int32_t)((x) * 0x10000UL))
#define Q17(x) ((int32_t)((x) * 0x20000UL))
#define Q18(x) ((int32_t)((x) * 0x40000UL))
#define Q19(x) ((int32_t)((x) * 0x80000UL))
#define Q20(x) ((int32_t)((x) * 0x100000UL))
#define Q21(x) ((int32_t)((x) * 0x200000UL))
#define Q22(x) ((int32_t)((x) * 0x400000UL))
#define Q23(x) ((int32_t)((x) * 0x800000UL))
#define Q24(x) ((int32_t)((x) * 0x1000000UL))
#define Q25(x) ((int32_t)((x) * 0x2000000UL))
#define Q26(x) ((int32_t)((x) * 0x4000000UL))
#define Q27(x) ((int32_t)((x) * 0x8000000UL))
#define Q28(x) ((int32_t)((x) * 0x10000000UL))
#define Q29(x) ((int32_t)((x) * 0x20000000UL))
#define Q30(x) ((int32_t)((x) * 0x40000000UL))
#define Q31(x) ((int32_t)((x) * 0x80000000UL))

#endif // Q_H