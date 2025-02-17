#ifndef DIAG_H
#define DIAG_H

//#include <LibPRINTF.h> // LibPRINTF has all the stuff, but it's much bigger

#include "simple_PRINTF.h"
#define PRINTF simplePrintf // Set to 'PRINTF' if you want to use LibPRINTF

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

#ifndef DIAG_NO_AUTO_NEWLINE
#define DIAG_AUTO_NEWLINE(fmt) fmt "\n"
#else
#define DIAG_AUTO_NEWLINE(fmt) fmt
#endif // DIAG_NO_AUTO_NEWLINE

#if DIAG_LVL >= DIAG_LVL_ERR
#define DIAG_ERROR(fmt, ...) PRINTF(DIAG_PREFIX DIAG_AUTO_NEWLINE(fmt), ##__VA_ARGS__)
#else
#define DIAG_ERROR(fmt, ...)
#endif  // DIAG_LVL >= ERR

#if DIAG_LVL >= DIAG_LVL_WARN
#define DIAG_WARNING(fmt, ...) PRINTF(DIAG_PREFIX DIAG_AUTO_NEWLINE(fmt), ##__VA_ARGS__)
#else
#define DIAG_WARNING(fmt, ...)
#endif  // DIAG_LVL >= WARN

#if DIAG_LVL >= DIAG_LVL_INFO
#define DIAG_INFO(fmt, ...) PRINTF(DIAG_PREFIX DIAG_AUTO_NEWLINE(fmt), ##__VA_ARGS__)
#else
#define DIAG_INFO(fmt, ...)
#endif  // DIAG_LVL >= INFO

#if DIAG_LVL >= DIAG_LVL_DBG
#define DIAG_DEBUG(fmt, ...) PRINTF(DIAG_PREFIX DIAG_AUTO_NEWLINE(fmt), ##__VA_ARGS__)
#else
#define DIAG_DEBUG(fmt, ...)
#endif  // DIAG_LVL >= DBG

#if DIAG_LVL >= DIAG_LVL_DBG2
#define DIAG_DEBUG2(fmt, ...) PRINTF(DIAG_PREFIX DIAG_AUTO_NEWLINE(fmt), ##__VA_ARGS__)
#else
#define DIAG_DEBUG2(fmt, ...)
#endif  // DIAG_LVL >= DBG2



#endif  // DIAG_H