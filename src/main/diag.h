#ifndef DIAG_H
#define DIAG_H

//#include <LibPRINTF.h> // LibPRINTF has all the stuff, but it's much bigger

#include "simple_PRINTF.h"
#define PRINTF simplePrintf // Set to 'PRINTF' if you want to use LibPRINTF
#define PRINTSTR simplePrint

#include "diag_lvl.h"

#ifndef DIAG_PREFIX
#define DIAG_PREFIX ""
#endif // DIAG_PREFIX


#ifndef DIAG_LVL
//#define DIAG_LVL DIAG_LVL_INVO
#error "No DIAG_LVL defined"
#endif  // DIAG_LVL

#if DIAG_LVL == DIAG_LVL_NONE
#define DIAG_ERROR()
#define DIAG_WARNING()
#define DIAG_INFO()
#define DIAG_DEBUG()
#define DIAG_DEBUG2()
#endif

// NOTE: string literal concatenation in the avr-gcc, e.g. `"longstring1" "string2"` => `"longstring1string2"` works, but it
// requires 1 byte of global RAM per literal string character on the left hand side. In the example above, "longstring1" 
// takes up 11 characters, and so gcc will allocate 11 bytes of global RAM to perform the concatenation at runtime. This 
// is NOT done by the preprocessor, and is why the DIAG_PREFIX and DIAG_AUTO_NEWLINE directives are not concatenated with 
// the `fmt`

#ifndef DIAG_NO_AUTO_NEWLINE
#define DIAG_AUTO_NEWLINE ; PRINTSTR("\n")
#else
#define DIAG_AUTO_NEWLINE
#endif // DIAG_NO_AUTO_NEWLINE

#if DIAG_LVL >= DIAG_LVL_ERR
#define DIAG_ERROR(fmt, ...) PRINTSTR(DIAG_PREFIX); PRINTF(fmt, ##__VA_ARGS__) DIAG_AUTO_NEWLINE
#else
#define DIAG_ERROR(fmt, ...)
#endif  // DIAG_LVL >= ERR

#if DIAG_LVL >= DIAG_LVL_WARN
#define DIAG_WARNING(fmt, ...) PRINTSTR(DIAG_PREFIX); PRINTF(fmt, ##__VA_ARGS__) DIAG_AUTO_NEWLINE
#else
#define DIAG_WARNING(fmt, ...)
#endif  // DIAG_LVL >= WARN

#if DIAG_LVL >= DIAG_LVL_INFO
#define DIAG_INFO(fmt, ...) PRINTSTR(DIAG_PREFIX); PRINTF(fmt, ##__VA_ARGS__) DIAG_AUTO_NEWLINE
#else
#define DIAG_INFO(fmt, ...)
#endif  // DIAG_LVL >= INFO

#if DIAG_LVL >= DIAG_LVL_DBG
#define DIAG_DEBUG(fmt, ...) PRINTSTR(DIAG_PREFIX); PRINTF(fmt, ##__VA_ARGS__) DIAG_AUTO_NEWLINE
#else
#define DIAG_DEBUG(fmt, ...)
#endif  // DIAG_LVL >= DBG

#if DIAG_LVL >= DIAG_LVL_DBG2
#define DIAG_DEBUG2(fmt, ...) PRINTSTR(DIAG_PREFIX); PRINTF(fmt, ##__VA_ARGS__) DIAG_AUTO_NEWLINE
#else
#define DIAG_DEBUG2(fmt, ...)
#endif  // DIAG_LVL >= DBG2

#define DIAG_FOO(fmt, ...) simplePrintf(fmt, ##__VA_ARGS__)

#endif  // DIAG_H