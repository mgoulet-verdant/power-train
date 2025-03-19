#ifndef DIAG_H
#define DIAG_H

//#include <LibPrintf.h> // LibPrintf has all the stuff, but it's much bigger
#include "simple_printf.h"

// Supports direct-serial and buffered mode. Interrupt code should define DIAG_BUFFER_MODE so that it can freely
// produce diagnostic output, and rely on main-loop code to pull data out using `simplePrintReadBuf`. By default
// data is outputted directly to the serial port.
#ifndef DIAG_BUFFER_MODE
#define PRINTF simplePrintf // Set to 'printf' if you want to use LibPrintf
#define PRINTSTR simplePrint
#else
#define PRINTF simplePrintfBuf
#define PRINTSTR simplePrintBuf
#endif

#include "diag_lvl.h"

#ifndef DIAG_PREFIX
#define DIAG_PREFIX ""
#endif // DIAG_PREFIX

// By default, uses the "F" macro to reinterpret strings in program memory (flash) into special "PGM" pointers
// simplePrintf can process these or direct in-memory strings. It is recommended to leave this alone. If 
// in-memory messages are needed, define DIAG_RAM before including diag.h
#ifndef DIAG_RAM
#define DIAG_FLASH F
#else
#define DIAG_FLASH
#endif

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


#define STR(x) #x

// NOTE: string literal concatenation in the avr-gcc, e.g. `"longstring1" "string2"` => `"longstring1string2"` works, but it
// requires 1 byte of global RAM per literal string character on the left hand side. In the example above, "longstring1" 
// takes up 11 characters, and so gcc will allocate 11 bytes of global RAM to perform the concatenation at runtime. This 
// is NOT done by the preprocessor, and is why the DIAG_PREFIX and DIAG_AUTO_NEWLINE directives are not concatenated with 
// the `fmt`

#ifndef DIAG_NO_AUTO_NEWLINE
#define DIAG_AUTO_NEWLINE "\n"
#else
#define DIAG_AUTO_NEWLINE
#endif // DIAG_NO_AUTO_NEWLINE

#if DIAG_LVL >= DIAG_LVL_ERR
#define DIAG_ERROR(fmt, ...) PRINTF(DIAG_FLASH(DIAG_PREFIX fmt DIAG_AUTO_NEWLINE), ##__VA_ARGS__)
#else
#define DIAG_ERROR(fmt, ...)
#endif  // DIAG_LVL >= ERR

#if DIAG_LVL >= DIAG_LVL_WARN
#define DIAG_WARNING(fmt, ...) PRINTF(DIAG_FLASH(DIAG_PREFIX fmt DIAG_AUTO_NEWLINE), ##__VA_ARGS__)
#else
#define DIAG_WARNING(fmt, ...)
#endif  // DIAG_LVL >= WARN

#if DIAG_LVL >= DIAG_LVL_INFO
#define DIAG_INFO(fmt, ...) PRINTF(DIAG_FLASH(DIAG_PREFIX fmt DIAG_AUTO_NEWLINE), ##__VA_ARGS__)
#else
#define DIAG_INFO(fmt, ...)
#endif  // DIAG_LVL >= INFO

#if DIAG_LVL >= DIAG_LVL_DBG
#define DIAG_DEBUG(fmt, ...) PRINTF(DIAG_FLASH(DIAG_PREFIX fmt DIAG_AUTO_NEWLINE), ##__VA_ARGS__)
#else
#define DIAG_DEBUG(fmt, ...)
#endif  // DIAG_LVL >= DBG

#if DIAG_LVL >= DIAG_LVL_DBG2
#define DIAG_DEBUG2(fmt, ...) PRINTF(DIAG_FLASH(DIAG_PREFIX fmt DIAG_AUTO_NEWLINE), ##__VA_ARGS__)
#else
#define DIAG_DEBUG2(fmt, ...)
#endif  // DIAG_LVL >= DBG2

#ifdef DIAG_PLOT_ENABLED
#define DIAG_PLOT(fmt, ...) PRINTF(DIAG_FLASH(fmt DIAG_AUTO_NEWLINE), ##__VA_ARGS__)
#else
#define DIAG_PLOT(fmt, ...)
#endif  // DIAG_LVL >= DBG2

#endif  // DIAG_H