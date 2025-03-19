#include <avr/pgmspace.h>  // For Flash utils
#include <stdarg.h>        // For va_args
#include <Arduino.h>

#include "simple_printf.h"
#include "memory_stream.h"  // For buffering

size_t copyFString(const __FlashStringHelper* ffmt, char* buf, size_t bufLen);
int simplePrintfInternal(const char* fmt, Stream& stream, va_list args);
size_t isFmt(const char* currChar, bool& isLong, char& fmtSpec, char& padChar, size_t& padCount);
bool isFmtSpec(char fmtChar);
bool isPadding(char fmtChar, size_t& padCount);
size_t printHex(uint16_t hex, Stream& stream, bool lower = true);
size_t printHex(uint32_t hex, Stream& stream, bool lower = true, size_t numBytes = sizeof(uint32_t));

#ifndef SIMPLE_PRINTF_NO_PAD
size_t printDecimalPadding(int32_t dec32, size_t padCount, char padChar, Stream& stream);
size_t printHexPadding(uint32_t valU32, size_t padCount, char padChar, Stream& stream);
size_t printPaddingPrefix(size_t padWidth, char padChar, Stream& stream);
#endif

// ----------------------------------------------------------------------------
// Buffered implementation
// ----------------------------------------------------------------------------
MemoryStream g_memoryStream;

size_t simplePrintReadBuf(char* buf, size_t bufSize) {
  size_t streamReadSize = g_memoryStream.read(buf, bufSize);
  // simplePrintf("simplePrintReadBuf: Returning %d\n", streamReadSize);
  // for (int i = 0; i < streamReadSize; i++) {
  //   simplePrintf("simplePrintReadBuf: %d: %d (%c)\n", i, buf[i], buf[i]);
  // }
  return streamReadSize;
}

size_t simplePrintFlushBuf(Stream& stream) {
  return g_memoryStream.copyTo(stream);
}

int simplePrintBuf(const char* str) {
  return g_memoryStream.print(str);
}

int simplePrintfBuf(const __FlashStringHelper* fstr) {
  return g_memoryStream.print(fstr);
}

int simplePrintfBuf(const char* fmt, ...) {
  va_list args;
  va_start(args, fmt);
  simplePrintfInternal(fmt, g_memoryStream, args);
  va_end(args);
}

int simplePrintfBuf(const __FlashStringHelper* ffmt, ...) {
  char fmt[128];
  copyFString(ffmt, fmt, sizeof(fmt));
  va_list args;
  va_start(args, ffmt);
  simplePrintfInternal(fmt, g_memoryStream, args);
  va_end(args);
}

void simplePrintBufDump() {
  g_memoryStream.dumpState();
}

// ----------------------------------------------------------------------------
// Direct-Serial implementation
// ----------------------------------------------------------------------------

int simplePrint(const char* str) {
  return Serial.print(str);
}

int simplePrint(const __FlashStringHelper* fstr) {
  return Serial.print(fstr);
}


int simplePrintf(const char* fmt, ...) {
  va_list args;
  va_start(args, fmt);
  simplePrintfInternal(fmt, Serial, args);
  va_end(args);
}

int simplePrintf(const __FlashStringHelper* ffmt, ...) {
  char fmt[128];
  copyFString(ffmt, fmt, sizeof(fmt));
  va_list args;
  va_start(args, ffmt);
  simplePrintfInternal(fmt, Serial, args);
  va_end(args);
}

// ----------------------------------------------------------------------------
// Internal generic functions
// ----------------------------------------------------------------------------

int simplePrintfInternal(const char* fmt, Stream& stream, va_list args) {
  int printedChars = 0;
  const char* currChar = fmt;
  while (*currChar != 0) {
    bool isLong = false;
    char fmtSpec = 0;
    char padChar = 0;
    size_t padCount = 0;
    size_t fmtSize = isFmt(currChar, isLong, fmtSpec, padChar, padCount);

    if (fmtSize == 0) {
      printedChars += stream.write((char)*currChar);
      currChar++;
      continue;
    }

    currChar += fmtSize;

    if (!isLong) {
      switch (fmtSpec) {
        case 'u':
          {
            uint16_t u = va_arg(args, uint16_t);
#ifndef SIMPLE_PRINTF_NO_PAD
            printedChars += printDecimalPadding((uint32_t)u, padCount, padChar, stream);
#endif  // SIMPLE_PRINTF_NO_PAD
            printedChars += stream.print(u);
            break;
          }
        case 'd':
          {
            int16_t d = va_arg(args, int16_t);
#ifndef SIMPLE_PRINTF_NO_PAD
            printedChars += printDecimalPadding((int32_t)d, padCount, padChar, stream);
#endif  // SIMPLE_PRINTF_NO_PAD
            printedChars += stream.print(d);
            break;
          }
        case 'x':
          {
            uint16_t x = va_arg(args, uint16_t);
#ifndef SIMPLE_PRINTF_NO_PAD
            printedChars += printHexPadding((uint32_t)x, padCount, padChar, stream);
#endif  // SIMPLE_PRINTF_NO_PAD
            printedChars += printHex(x, stream);
            //printedChars += g_ovStream.print(x, 16);
            break;
          }
        case 'X':
          {
            uint16_t x = va_arg(args, uint16_t);
#ifndef SIMPLE_PRINTF_NO_PAD
            printedChars += printHexPadding((uint32_t)x, padCount, padChar, stream);
#endif  // SIMPLE_PRINTF_NO_PAD
            printedChars += printHex(x, stream, false);
            break;
          }
        case 's':
          {
            const char* str = va_arg(args, const char*);
            printedChars += stream.print(str);
            break;
          }
        case 'c':
          {
            const char c = va_arg(args, int16_t);  // Char is really 2 bytes
            printedChars += stream.print(c);
            break;
          }
      }
      continue;
    }

    // Must be isLong
    switch (fmtSpec) {
      case 'u':
        {
          uint32_t u = va_arg(args, uint32_t);
#ifndef SIMPLE_PRINTF_NO_PAD
          printedChars += printDecimalPadding(u, padCount, padChar, stream);
#endif  // SIMPLE_PRINTF_NO_PAD
          printedChars += stream.print(u);
          break;
        }
      case 'd':
        {
          int32_t d = va_arg(args, int32_t);
#ifndef SIMPLE_PRINTF_NO_PAD
          printedChars += printDecimalPadding(d, padCount, padChar, stream);
#endif  // SIMPLE_PRINTF_NO_PAD
          printedChars += stream.print(d);
          break;
        }
      case 'x':
        {
          uint32_t x = va_arg(args, uint32_t);
#ifndef SIMPLE_PRINTF_NO_PAD
          printedChars += printHexPadding(x, padCount, padChar, stream);
#endif  // SIMPLE_PRINTF_NO_PAD
          printedChars += printHex(x, stream);
          break;
        }
      case 'X':
        {
          uint32_t x = va_arg(args, uint32_t);
#ifndef SIMPLE_PRINTF_NO_PAD
          printedChars += printHexPadding(x, padCount, padChar, stream);
#endif  // SIMPLE_PRINTF_NO_PAD
          printedChars += printHex(x, stream, false);
          break;
        }
    }
  }
  va_end(args);
  return printedChars;
}


size_t isFmt(const char* currChar, bool& isLong, char& fmtSpec, char& padChar, size_t& padCount) {
  if (*currChar != '%') {
    return 0U;
  }

  const char fmtChar1 = *(currChar + 1);
  const char fmtChar2 = fmtChar1 != 0 ? *(currChar + 2) : 0;
  const char fmtChar3 = fmtChar2 != 0 ? *(currChar + 3) : 0;
  const char fmtChar4 = fmtChar3 != 0 ? *(currChar + 4) : 0;

  if (isFmtSpec(fmtChar1)) {
    isLong = false;
    fmtSpec = fmtChar1;
    padChar = 0;
    padCount = 0;
    return 2U;  // For '%' + '<spec>'
  }

  if (fmtChar1 == 'l' && isFmtSpec(fmtChar2)) {
    isLong = true;
    fmtSpec = fmtChar2;
    padChar = 0;
    padCount = 0;
    return 3U;  // For '%' + 'l' + '<spec>'
  }

  if (fmtChar1 == 0 || fmtChar2 == 0 || fmtChar3 == 0) {
    return 0U;
  }

  if (isPadding(fmtChar2, padCount)) {
    padChar = fmtChar1;
    if (isFmtSpec(fmtChar3)) {
      isLong = false;
      fmtSpec = fmtChar3;
      return 4U;  // For '%' + 'pad' + '<padCount>' + '<spec>'
    }

    if (fmtChar3 == 'l' && isFmtSpec(fmtChar4)) {
      isLong = true;
      fmtSpec = fmtChar4;
      return 5U;  // For '%' + 'pad' + '<padCount>' + 'l' + '<spec>'
    }
  }
  return 0U;
}

size_t copyFString(const __FlashStringHelper* ffmt, char* buf, size_t bufLen) {
  buf[bufLen - 1] = 0;
  PGM_P p = reinterpret_cast<PGM_P>(ffmt);
  size_t n = 0;
  uint8_t c;
  do {
    c = pgm_read_byte(p++);
    buf[n++] = c;
  } while (c != 0 && n < (bufLen - 1));
}

bool isFmtSpec(char fmtChar) {
  switch (fmtChar) {
    case 'd':
    case 'u':
    case 'x':
    case 'X':
    case 's':
    case 'c':
      return true;
  }
  return false;
}

bool isPadding(char fmtChar, size_t& padCount) {
  if (fmtChar >= '0' && fmtChar <= '9') {
    padCount = fmtChar - '0';
    return true;
  }

  if (fmtChar >= 'A' && fmtChar <= 'F') {
    padCount = fmtChar - 'A' + 10;
    return true;
  }

  if (fmtChar >= 'a' && fmtChar <= 'f') {
    padCount = fmtChar - 'a' + 10;
    return true;
  }
  return false;
}

#ifndef SIMPLE_PRINTF_NO_PAD
size_t printDecimalPadding(int32_t dec32, size_t padCount, char padChar, Stream& stream) {
  bool isNegative = dec32 < 0;
  const int32_t dec32Magnitude = isNegative ? dec32 * -1L : dec32;
  const size_t magnitudeWidth =
    dec32Magnitude >= 1000000000 ? 10 : dec32Magnitude >= 100000000 ? 9
                                      : dec32Magnitude >= 10000000  ? 8
                                      : dec32Magnitude >= 1000000   ? 7
                                      : dec32Magnitude >= 100000    ? 6
                                      : dec32Magnitude >= 10000     ? 5
                                      : dec32Magnitude >= 1000      ? 4
                                      : dec32Magnitude >= 100       ? 3
                                      : dec32Magnitude >= 10        ? 2
                                                                    : 1;
  const size_t decWidth = isNegative ? magnitudeWidth + 1 : magnitudeWidth;
  const size_t padWidth = decWidth > padCount ? 0 : padCount - decWidth;
  return printPaddingPrefix(padWidth, padChar, stream);
}

size_t printDecimalPadding(uint32_t valU32, size_t padCount, char padChar, Stream& stream) {
  const size_t decWidth =
    valU32 >= 1000000000UL ? 10 : valU32 >= 100000000UL ? 9
                                : valU32 >= 10000000UL  ? 8
                                : valU32 >= 1000000UL   ? 7
                                : valU32 >= 100000UL    ? 6
                                : valU32 >= 10000UL     ? 5
                                : valU32 >= 1000UL      ? 4
                                : valU32 >= 100UL       ? 3
                                : valU32 >= 10UL        ? 2
                                                        : 1;
  const size_t padWidth = decWidth > padCount ? 0 : padCount - decWidth;
  return printPaddingPrefix(padWidth, padChar, stream);
}

size_t printHexPadding(uint32_t valU32, size_t padCount, char padChar, Stream& stream) {
  const size_t hexWidth =
    valU32 >= 0x10000000UL ? 8 : valU32 >= 0x1000000UL ? 7
                               : valU32 >= 0x100000UL  ? 6
                               : valU32 >= 0x10000UL   ? 5
                               : valU32 >= 0x1000UL    ? 4
                               : valU32 >= 0x100UL     ? 3
                               : valU32 >= 0x10UL      ? 2
                                                       : 1;
  const size_t padWidth = hexWidth > padCount ? 0 : padCount - hexWidth;
  return printPaddingPrefix(padWidth, padChar, stream);
}

size_t printPaddingPrefix(size_t padWidth, char padChar, Stream& stream) {
  size_t printedChars = 0;
  for (int i = 0; i < padWidth; i++) {
    printedChars += stream.print(padChar);
  }
}
#endif  // SIMPLE_PRINTF_NO_PAD

size_t printHex(uint16_t hex, Stream& stream, bool lower) {
  return printHex((uint32_t)hex, stream, lower, sizeof(uint16_t));
}

size_t printHex(uint32_t hex, Stream& stream, bool lower, size_t numBytes) {
  size_t printedChars = 0;
  bool gotNonZero = false;
  for (int nibble = (numBytes * 2) - 1; nibble >= 0; nibble--) {
    uint8_t nibbleVal = (hex & (uint32_t)(0xFUL << (nibble * 4))) >> (nibble * 4);
    if (nibbleVal == 0) {
      if (!gotNonZero && nibble > 0) {
        continue;
      }
    }
    gotNonZero = true;
    char baseHex = lower ? 'a' : 'A';
    char c = nibbleVal < 10 ? (char)('0' + nibbleVal) : (char)(baseHex + (nibbleVal - 10));
    printedChars += stream.print(c);
  }
  return printedChars;
}