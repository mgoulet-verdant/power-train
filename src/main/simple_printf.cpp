#include "simple_printf.h"

#include <stdarg.h>

#include <HardwareSerial.h>
#include <LibPrintf.h>

size_t printHex(uint16_t hex, bool lower = true);

size_t printHex(uint32_t hex, bool lower = true, size_t numBytes = sizeof(uint32_t));

size_t isFmt(const char* currChar, bool& isLong, char& fmtSpec, char& padChar, size_t& padCount);

bool isFmtSpec(char fmtChar);

bool isPadding(char fmtChar, size_t& padCount);

int simplePrintf(const char* fmt, ...) {
  int printedChars = 0;
  va_list args;
  va_start(args, fmt);
  const char* currChar = fmt;
  while (*currChar != 0) {
    bool isLong = false;
    char fmtSpec = 0;
    char padChar = 0;
    size_t padCount = 0;
    size_t fmtSize = isFmt(currChar, isLong, fmtSpec, padChar, padCount);
    printf("fmtSize=%d, currChar=%c (%d), isLong=%d, fmtSpec=%c (%d), padChar=%c (%d), padCount=%d\n", fmtSize, *currChar, (uint16_t)*currChar, isLong, fmtSpec, (uint16_t)fmtSpec, padChar, (uint16_t)padChar, padCount);
    printf("currChar=%c\n", *currChar);
    
    if (fmtSize == 0) {
      printedChars += Serial.write((char)*currChar);
      currChar++;
      continue;
    }

    currChar += fmtSize;

    if (!isLong) {
      switch (fmtSpec) {
        case 'u':
          {
            //printf("Got u\n");
            uint16_t u = va_arg(args, uint16_t);
            printedChars += Serial.print(u);
            break;
          }
        case 'd':
          {
            //printf("Got d\n");
            int16_t d = va_arg(args, int16_t);
            printedChars += Serial.print(d);
            break;
          }
        case 'x':
          {
            //printf("Got x\n");
            uint16_t x = va_arg(args, uint16_t);
            printedChars += printHex(x);
            //printedChars += Serial.print(x, 16);
            break;
          }
        case 'X':
          {
            //printf("Got X\n");
            uint16_t x = va_arg(args, uint16_t);
            printedChars += printHex(x, false);
            //printedChars += Serial.print(x, 16);
            break;
          }
      }
      continue;
    }

    // Must be isLong
    switch (fmtSpec) {
      case 'u':
        {
          //printf("Got lu\n");
          uint32_t u = va_arg(args, uint32_t);
          printedChars += Serial.print(u);
          break;
        }
      case 'd':
        {
          //printf("Got ld\n");
          int32_t d = va_arg(args, int32_t);
          printedChars += Serial.print(d);
          break;
        }
      case 'x':
        {
          //printf("Got lx\n");
          uint32_t x = va_arg(args, uint32_t);
          printedChars += printHex(x);
          break;
        }
      case 'X':
        {
          //printf("Got lX\n");
          uint32_t x = va_arg(args, uint32_t);
          printedChars += printHex(x, false);
          break;
        }
    }
  }
  //printf("Returning printedChars=%d\n", printedChars);
  va_end(args);
  return printedChars;
}

size_t isFmt(const char* currChar, bool& isLong, char& fmtSpec, char& padChar, size_t& padCount) {
  printf("isFmt: currChar=%c\n", *currChar);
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
    return 2U; // For '%' + '<spec>'
  }

  if (fmtChar1 == 'l' && isFmtSpec(fmtChar2)) {
    isLong = true;
    fmtSpec = fmtChar2;
    padChar = 0;
    padCount = 0;
    return 3U; // For '%' + 'l' + '<spec>'
  }

  if (fmtChar1 == 0 || fmtChar2 == 0 || fmtChar3 == 0) {
    return 0U;
  }

  if (isPadding(fmtChar2, padCount)) {
    padChar = fmtChar1;
    if (isFmtSpec(fmtChar3)) {
      isLong = false;
      fmtSpec = fmtChar3;
      return 4U; // For '%' + 'pad' + '<padCount>' + '<spec>'
    }

    if (fmtChar3 == 'l' && isFmtSpec(fmtChar4)) {
      isLong = true;
      fmtSpec = fmtChar4;
      return 5U; // For '%' + 'pad' + '<padCount>' + 'l' + '<spec>'
    }
  }
  return 0U;
}

bool isFmtSpec(char fmtChar) {
  switch (fmtChar) {
    case 'd':
    case 'u':
    case 'x':
    case 'X':
      return true;
  }
  return false;
}

bool isPadding(char fmtChar, size_t& padCount) {
  if (fmtChar >= '0' && fmtChar <= '9') {
    padCount = fmtChar - '0';
    return true;
  }
  // TODO: Support A-F or a-f
  return false;
}

size_t printHex(uint16_t hex, bool lower) {
  return printHex((uint32_t)hex, lower, sizeof(uint16_t));
}

size_t printHex(uint32_t hex, bool lower, size_t numBytes) {
  size_t printedChars = 0;
  bool gotNonZero = false;
  //printf("hex=%lx, numBytes=%d\n", hex, numBytes);
  for (int nibble = (numBytes * 2) - 1; nibble >= 0; nibble--) {
    uint8_t nibbleVal = (hex & (uint32_t)(0xFUL << (nibble * 4))) >> (nibble * 4);
    //printf("nibble=%d, nibbleVal=%x\n", nibble, nibbleVal);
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