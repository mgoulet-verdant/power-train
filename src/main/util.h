#ifndef UTIL_H
#define UTIL_H

#define NOP __asm__("nop")
#define POLL_UNTIL(condition)                                                                                                                        \
  while (!(condition)) {                                                                                                                             \
    NOP;                                                                                                                                             \
  }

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

#endif // UTIL_H