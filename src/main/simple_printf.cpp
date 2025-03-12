#include <avr/pgmspace.h>
#include "simple_printf.h"
#include <stdarg.h>          // For va_args
#include <HardwareSerial.h>  // For direct serial outputting

size_t copyFString(const __FlashStringHelper* ffmt, char* buf, size_t bufLen);
int simplePrintfInternal(const char* fmt, bool doBuffer, va_list args);
size_t isFmt(const char* currChar, bool& isLong, char& fmtSpec, char& padChar, size_t& padCount);
bool isFmtSpec(char fmtChar);
bool isPadding(char fmtChar, size_t& padCount);
size_t printHex(uint16_t hex, bool doBuffer, bool lower = true);
size_t printHex(uint32_t hex, bool doBuffer, bool lower = true, size_t numBytes = sizeof(uint32_t));

#ifndef SIMPLE_PRINTF_NO_PAD
size_t printDecimalPadding(int32_t dec32, size_t padCount, char padChar, bool doBuffer);
size_t printHexPadding(uint32_t valU32, size_t padCount, char padChar, bool doBuffer);
size_t printPaddingPrefix(size_t padWidth, char padChar, bool doBuffer);
#endif

class BufferableStream : public Stream {
public:
  BufferableStream();

  size_t read(char* buf, size_t bufSize);

  virtual size_t write(uint8_t);
  virtual int available();
  virtual int read();
  virtual int peek();

private:
  int available(size_t head, size_t tail);

  static const size_t BufferSize = 256;
  static const size_t BufferCapacity = BufferSize - 1;
  char _buffer[BufferSize];
  uint8_t _head;
  uint8_t _tail;
};

BufferableStream::BufferableStream()
  : _head(1),
    _tail(0){};

size_t BufferableStream::read(char* buf, size_t bufSize) {
  size_t head = _head;
  size_t tail = _tail;

  // Compute the first chunk size; when head is bigger than tail, there is only one chunk from the tail to the head.
  // When the head less than or equal to the tail, it means there is a wrap-around. So the first chunk is from the
  // tail to the end of the buffer.
  size_t firstChunkSize = head > tail ? head - tail - 1 : BufferSize - tail;
  size_t firstChunkMax = firstChunkSize <= bufSize ? firstChunkSize : bufSize;
  memcpy(buf, _buffer + tail, firstChunkMax);
  tail += firstChunkMax;

  if (firstChunkMax < bufSize) {
    size_t remaining = bufSize - firstChunkMax;
    size_t secondChunkSize = head < tail ? head : 0U;
    size_t secondChunkMax = secondChunkSize > remaining ? remaining : secondChunkSize;
    memcpy(buf + firstChunkMax, _buffer, secondChunkMax);
    tail += secondChunkMax;
    return firstChunkMax + secondChunkMax;
  }

  return firstChunkMax;
}


size_t BufferableStream::write(uint8_t b) {
  if (available() < BufferCapacity) {
    Serial.print("BufferableStream::write: head=");
    Serial.print(_head);
    Serial.print(", b=");
    Serial.println(b);
    _buffer[_head++] = b;
  }
}

int BufferableStream::available() {
  return available(_head, _tail);
}

int BufferableStream::available(size_t head, size_t tail) {
  if (head > tail) {
    return BufferSize - head + tail - 1;
  }
  return tail - head;
}

int BufferableStream::read() {
  if (available() > 0) {
    return _buffer[_tail++];
  }
}

int BufferableStream::peek() {
  return Serial.peek();
}

BufferableStream g_bufferableStream;

size_t simplePrintReadBuf(char* buf, size_t bufSize) {
  return g_bufferableStream.read(buf, bufSize);
}

int simplePrint(const char* str) {
  Serial.print("simplePrint (str): ");
  Serial.println(str);
  return Serial.print(str);
}

int simplePrint(const __FlashStringHelper* fstr) {
  Serial.print("simplePrint (flash): ");
  Serial.println(fstr);
  return Serial.print(fstr);
}

int simplePrintfBuf(const char* str) {
  return g_bufferableStream.print(str);
}

int simplePrintfBuf(const __FlashStringHelper* fstr) {
  return g_bufferableStream.print(fstr);
}

const bool DoBuffer = true;
const bool DoNotBuffer = false;

int simplePrintf(const char* fmt, ...) {
  va_list args;
  va_start(args, fmt);
  simplePrintfInternal(fmt, DoNotBuffer, args);
  va_end(args);
}

int simplePrintf(const __FlashStringHelper* ffmt, ...) {
  char fmt[128];
  copyFString(ffmt, fmt, sizeof(fmt));
  va_list args;
  va_start(args, ffmt);
  simplePrintfInternal(fmt, DoNotBuffer, args);
  va_end(args);
}

int simplePrintfBuf(const char* fmt, ...) {
  va_list args;
  va_start(args, fmt);
  simplePrintfInternal(fmt, DoBuffer, args);
  va_end(args);
}

int simplePrintfBuf(const __FlashStringHelper* ffmt, ...) {
  char fmt[128];
  copyFString(ffmt, fmt, sizeof(fmt));
  va_list args;
  va_start(args, ffmt);
  simplePrintfInternal(fmt, DoBuffer, args);
  va_end(args);
}

int simplePrintfInternal(const char* fmt, bool doBuffer, va_list args) {
  // Serial.print("simplePrintfInternal: doBuffer=");
  // Serial.print(doBuffer);
  // Serial.print(", fmt=");
  // Serial.println(fmt);
  
  int printedChars = 0;
  const char* currChar = fmt;
  while (*currChar != 0) {
    bool isLong = false;
    char fmtSpec = 0;
    char padChar = 0;
    size_t padCount = 0;
    size_t fmtSize = isFmt(currChar, isLong, fmtSpec, padChar, padCount);

    if (fmtSize == 0) {
      printedChars += doBuffer ? g_bufferableStream.write((char)*currChar) : Serial.write((char)*currChar);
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
            printedChars += printDecimalPadding((uint32_t)u, padCount, padChar, doBuffer);
#endif  // SIMPLE_PRINTF_NO_PAD
            printedChars += doBuffer ? g_bufferableStream.print(u) : Serial.print(u);
            break;
          }
        case 'd':
          {
            int16_t d = va_arg(args, int16_t);
#ifndef SIMPLE_PRINTF_NO_PAD
            printedChars += printDecimalPadding((int32_t)d, padCount, padChar, doBuffer);
#endif  // SIMPLE_PRINTF_NO_PAD
            printedChars += doBuffer ? g_bufferableStream.print(d) : Serial.print(d);
            break;
          }
        case 'x':
          {
            uint16_t x = va_arg(args, uint16_t);
#ifndef SIMPLE_PRINTF_NO_PAD
            printedChars += printHexPadding((uint32_t)x, padCount, padChar, doBuffer);
#endif  // SIMPLE_PRINTF_NO_PAD
            printedChars += printHex(x, doBuffer);
            //printedChars += g_ovStream.print(x, 16);
            break;
          }
        case 'X':
          {
            uint16_t x = va_arg(args, uint16_t);
#ifndef SIMPLE_PRINTF_NO_PAD
            printedChars += printHexPadding((uint32_t)x, padCount, padChar, doBuffer);
#endif  // SIMPLE_PRINTF_NO_PAD
            printedChars += printHex(x, doBuffer, false);
            break;
          }
        case 's':
          {
            const char* str = va_arg(args, const char*);
            // Serial.print("Got string format arg: ");
            // Serial.println(str);
            // printedChars += doBuffer ? g_bufferableStream.print(str) : Serial.print(str);
            break;
          }
        case 'c':
          {
            const char c = va_arg(args, int16_t);  // Char is really 2 bytes
            printedChars += doBuffer ? g_bufferableStream.print(c) : Serial.print(c);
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
          printedChars += printDecimalPadding(u, padCount, padChar, doBuffer);
#endif  // SIMPLE_PRINTF_NO_PAD
          printedChars += doBuffer ? g_bufferableStream.print(u) : Serial.print(u);
          break;
        }
      case 'd':
        {
          int32_t d = va_arg(args, int32_t);
#ifndef SIMPLE_PRINTF_NO_PAD
          printedChars += printDecimalPadding(d, padCount, padChar, doBuffer);
#endif  // SIMPLE_PRINTF_NO_PAD
          printedChars += doBuffer ? g_bufferableStream.print(d) : Serial.print(d);
          break;
        }
      case 'x':
        {
          uint32_t x = va_arg(args, uint32_t);
#ifndef SIMPLE_PRINTF_NO_PAD
          printedChars += printHexPadding(x, padCount, padChar, doBuffer);
#endif  // SIMPLE_PRINTF_NO_PAD
          printedChars += printHex(x, doBuffer);
          break;
        }
      case 'X':
        {
          uint32_t x = va_arg(args, uint32_t);
#ifndef SIMPLE_PRINTF_NO_PAD
          printedChars += printHexPadding(x, padCount, padChar, doBuffer);
#endif  // SIMPLE_PRINTF_NO_PAD
          printedChars += printHex(x, doBuffer, false);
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
size_t printDecimalPadding(int32_t dec32, size_t padCount, char padChar, bool doBuffer) {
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
  return printPaddingPrefix(padWidth, padChar, doBuffer);
}

size_t printDecimalPadding(uint32_t valU32, size_t padCount, char padChar, bool doBuffer) {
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
  return printPaddingPrefix(padWidth, padChar, doBuffer);
}

size_t printHexPadding(uint32_t valU32, size_t padCount, char padChar, bool doBuffer) {
  const size_t hexWidth =
    valU32 >= 0x10000000UL ? 8 : valU32 >= 0x1000000UL ? 7
                               : valU32 >= 0x100000UL  ? 6
                               : valU32 >= 0x10000UL   ? 5
                               : valU32 >= 0x1000UL    ? 4
                               : valU32 >= 0x100UL     ? 3
                               : valU32 >= 0x10UL      ? 2
                                                       : 1;
  const size_t padWidth = hexWidth > padCount ? 0 : padCount - hexWidth;
  return printPaddingPrefix(padWidth, padChar, doBuffer);
}

size_t printPaddingPrefix(size_t padWidth, char padChar, bool doBuffer) {
  size_t printedChars = 0;
  for (int i = 0; i < padWidth; i++) {
    printedChars += doBuffer ? g_bufferableStream.print(padChar) : Serial.print(padChar);
  }
}
#endif  // SIMPLE_PRINTF_NO_PAD

size_t printHex(uint16_t hex, bool doBuffer, bool lower) {
  return printHex((uint32_t)hex, doBuffer, lower, sizeof(uint16_t));
}

size_t printHex(uint32_t hex, bool doBuffer, bool lower, size_t numBytes) {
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
    printedChars += doBuffer ? g_bufferableStream.print(c) : Serial.print(c);
  }
  return printedChars;
}