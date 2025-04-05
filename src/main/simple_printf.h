#ifndef SIMPLE_PRINTF_H
#define SIMPLE_PRINTF_H

#include <WString.h>
#include <stdarg.h>
#include <Stream.h>

// Optionally disable padding - Saves >600 bytes on Nano
//#define SIMPLE_PRINTF_NO_PAD

/**
 * This function allows you to use printf-like outputting using a small footprint.
 * LibPrintf is much more capable than simplePrintf, however on a Nano it uses up a significant
 * amount of code space, even when floating-point and other extensions are disabled (based on instructions in 
 * their documnentation). Use LibPrintf if you want much fuller "printf" capability.
 *
 * Limitations:
 * - Depends on Arduino HardwareSerial for outputting formatted numbers and other data
 * - No support for 64-bit numbers
 * - No support for floating point
 * - Non-standard padding count spec (see below)
 * - Probably lots of other printf-standard formatting options that are not supported
 *
 * On a Nano, simplePrintf consumes about 3K of code with padding enabled. 
 *
 * simplePrintf supports the following (not totally standard) format tokens:
 * - %d - int16, decimal
 * - %u - uint16, decimal
 * - %x - uint16, hex, lowercase hex digits
 * - %X - uint16, hex, uppercase hex digits
 * - %s - zero-terminated char* string
 * - %c - char (actually uses 16-bits)
 * - %ld - int32, decimal
 * - %lu - uint32, decimal
 * - %lx - uint32, lowercase hex digits
 * - %lX - uint32, uppercase hex digits
 * 
 * For any of the number format tokens (d, u, x, X), including their long variants (ld, lu, lx, lX), a
 * numerical padding amount is allowed, followed by a padding char. For example, "% 8d" will print the
 * decimal value (ranging from 0, 65535) within 8 characters, and padding with a space (' ') to the left.
 * This is available for short and long numerical format tokens. A non-standard extension allows up to 15
 * characters of padding by allowing a-f or A-F as the pad count. For example, "% Cld" will print the number
 * -2100200300 with 12 characters, including the minus sign: " -2100200300". If the padding is insufficient
 * for the size of the number, the number digits spill over to the right.
 *
 * As with std-C printf or LibPrintf, va_args are nasty things that can easily crash your program. The format
 * tokens need to carefully align with the actual parameters you pass in. Use of the `diag` interface allows
 * you to disable all printouts for production code, which decreases the risk of bugs.
 */
int simplePrintf(const char* fmt, ...);
int simplePrintf(const __FlashStringHelper* ffmt, ...);

/**
 * Just like simplePrinf, except data is streamed into a memory buffer so that it can be read out using
 * simplePrintReadBuf
 */
int simplePrintfBuf(const char* fmt, ...);
int simplePrintfBuf(const __FlashStringHelper* ffmt, ...);

/**
 * Direct-string output
 */
int simplePrint(const char* str);
int simplePrint(const __FlashStringHelper* fstr);

/**
 * Just like simplePrint variants, except data is streamed into a memory buffer so that it can be read out using 
 * simplePrintReadBuf
 */
int simplePrintBuf(const char* str);
int simplePrintBuf(const __FlashStringHelper* fstr);

/**
 * Function for reading any data that was written using the buffering methods.
 */
size_t simplePrintReadBuf(char* buf, size_t bufSize);
size_t simplePrintFlushBuf(Stream& stream);

void simplePrintBufDump();


#endif  // SIMPLE_PRINTF