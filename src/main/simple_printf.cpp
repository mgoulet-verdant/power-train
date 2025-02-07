#include "simple_printf.h"

#include <stdarg.h>

#include <HardwareSerial.h>
#include <LibPrintf.h>

size_t printHex(uint16_t hex, bool lower = true);

int simplePrintf(const char* fmt, ...) {
  int printedChars = 0;
  va_list args;
  va_start(args, fmt);
  const char* currChar = fmt;
  while (*currChar != 0) {
    printf("currChar=%d\n", *currChar);
    if (*currChar != '%') {
      printf("Output: %c\n", *currChar);
      printedChars += Serial.write((char)*currChar);
      currChar++;
      continue;
    }

    // Looking at a format item
    const char fmtChar1 = *(currChar + 1);
    const char fmtChar2 = fmtChar1 != 0 ? *(currChar + 2) : 0;
    if (fmtChar1 == 0) {
      printf("fmtChar1 reached past end of string, string ended with a percent, returning %d\n", printedChars);
      // fmt went past end of string
      va_end(args);
      return printedChars;
    }

    if (fmtChar1 == '%') {
      printf("Found percent, so output a percent\n");
      Serial.write('%');
      printedChars++;
      currChar += 2;
      continue;
    }

    bool gotLong = false;
    bool gotShort = false;

    if (fmtChar1 == 'l' && fmtChar2 == 'u' || fmtChar2 == 'd' || fmtChar2 == 'x' || fmtChar2 == 'X') {
      gotLong = true;
      currChar += 3;
    } else if (fmtChar1 == 'u' || fmtChar1 == 'd' || fmtChar1 == 'x' || fmtChar1 == 'X') {
      gotShort = true;
      currChar += 2;
    } else {
      currChar += 1;
      continue;
    }

    if (gotShort) {
      printf("gotShort: %c\n", fmtChar1);
      switch (fmtChar1) {
        case 'u':
          {
            printf("Got u\n");
            uint16_t u = va_arg(args, uint16_t);
            printedChars += Serial.print(u);
            break;
          }
        case 'd': {
          printf("Got d\n");
          int16_t d = va_arg(args, int16_t);
          printedChars += Serial.print(d);
          break;
        }
        case 'x': {
          printf("Got x\n");
          uint16_t x = va_arg(args, uint16_t);
          printedChars += printHex(x);
          //printedChars += Serial.print(x, 16);
          break;
        }
        case 'X': {
          printf("Got X\n");
          uint16_t x = va_arg(args, uint16_t);
          printedChars += printHex(x, false);
          //printedChars += Serial.print(x, 16);
          break;
        }
      }
      continue;
    }

    // Must be gotLong
    printf("gotLong: %c\n", fmtChar2);
  }
  printf("Returning printedChars=%d\n", printedChars);
  va_end(args);
  return printedChars;
}

size_t printHex(uint16_t hex, bool lower) {
  size_t printedChars = 0;
  bool gotNonZero = false;
  printf("hex=%x\n", hex);
  for (int nibble = 3; nibble >= 0; nibble--) {
    uint8_t nibbleVal = (hex & (0xF << (nibble * 4))) >> (nibble * 4);
    printf("nibble=%d, nibbleVal=%x\n", nibble, nibbleVal);
    if (nibbleVal == 0) {
      if (!gotNonZero && nibble > 0) {
        continue;
      }
    }
    gotNonZero = true;
    char baseHex = lower ? 'a' : 'A';
    if (nibbleVal < 10) {
      printedChars += Serial.print((char)('0' + nibbleVal));
    } else {
      printedChars += Serial.print((char)(baseHex + (nibbleVal - 10)));
    }
  }
  return printedChars;
}