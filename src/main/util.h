#ifndef UTIL_H
#define UTIL_H

#define NOP __asm__("nop")
#define POLL_UNTIL(condition)                                                                                                                        \
  while (!(condition)) {                                                                                                                             \
    NOP;                                                                                                                                             \
  }

#endif // UTIL_H