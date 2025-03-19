#include "memory_stream.h"
#include "simple_printf.h"
#include <Arduino.h>

MemoryStream::MemoryStream()
  : _head(1),
    _tail(0) {}

static uint32_t writtenBytes = 0UL;

void MemoryStream::dumpState() {
  simplePrintf("MemoryStream: total=%ld, head=%d, tail=%d\n", writtenBytes, _head, _tail);
  for (int i = 0; i < 16; i++) {
    simplePrintf("%02X: ", (i % 16));
    for (int j = 0; j < 16; j++) {
      int index = i * 16 + j;
      if (index == _head && _head == _tail) {
        simplePrintf("-%02X+", _buffer[index]);
      } else if (index == _head) {
        simplePrintf(" %02X+", _buffer[index]);
      } else if (index == _tail) {
        simplePrintf("-%02X ", _buffer[index]);
      } else {
        simplePrintf(" %02X ", _buffer[index]);
      }
    }
    simplePrintf("\n");
  }
}

size_t MemoryStream::read(char* buf, size_t bufSize) {
  // Threading note: The application has two threads: main and interrupt (Controller Timer). The interrupt produces
  // data, and main consumes it. The interrupt has priority, so _head won't change during this function's execution.
  // Main only modifies _tail. Thus, it's safe to access _head directly and modify _tail within this function.
  // However, _head can change during execution of this function (though it can never run past _tail), so capture a
  // copy so that results are consistent as the two chunks are computed.
  size_t head = _head;

  size_t avail = available(head, _tail);

  // Skip all the work if the buffer is empty
  if (avail == 0) {
    return 0;
  }

  // Compute the first chunk size; when head is bigger than tail, there is only one chunk from the tail to the head.
  // When the head is less than or equal to the tail, it means there is a wrap-around. So the first chunk is from the
  // tail to the end of the buffer. The buffer is full when the head and tail are equal.
  size_t firstChunkSize = head > _tail ? head - _tail - 1 : SIZE - _tail - 1;
  size_t firstChunkMax = firstChunkSize <= bufSize ? firstChunkSize : bufSize;

  //simplePrintf("avail=%d, head=%d, _tail=%d, firstChunkSize=%d, firstChunkMax=%d\n", avail, head, _tail, firstChunkSize, firstChunkMax);

  // Copy the first chunk into the given outgoing buffer
  if (firstChunkMax > 0) {
    size_t readStart = _tail + 1;
    //simplePrintf("Copy firstChunkMax starting at %d\n", readStart);
    memcpy(buf, _buffer + readStart, firstChunkMax);
    // for (int i = 0; i < firstChunkMax; i++) {
    //   simplePrintf("memcpy: %d (%c)\n", buf[i], buf[i]);
    // }
  }

  // Advance and possibly wrap the tail
  _tail = (_tail + firstChunkMax) % SIZE;

  // Check if there is still room in the outgoing buffer after getting the first chunk
  if (firstChunkMax < bufSize) {
    size_t remaining = bufSize - firstChunkMax;

    // The second chunk is only applicable when the head has wrapped around and is less than the tail (first chunk was
    // from the tail to the end of the buffer, second chunk is from the beginning of the buffer to the head).
    size_t secondChunkSize = head <= _tail ? head : 0U;

    // Cap the second chunk to never exceed the given outgoing buffer size
    size_t secondChunkMax = secondChunkSize > remaining ? remaining : secondChunkSize;

    // Copy the second chunk into the given outgoing buffer
    //simplePrintf("Copy secondChunkMax=%d\n", secondChunkMax);
    if (secondChunkMax > 0) {
      memcpy(buf + firstChunkMax, _buffer, secondChunkMax);
    }

    // Advance and possibly wrap the tail
    _tail = (_tail + secondChunkMax) % SIZE;

    //simplePrintf("returning both firstChunkMax and secondChunkMax\n");

    return firstChunkMax + secondChunkMax;
  }

  //simplePrintf("returning only firstChunkMax\n");
  return firstChunkMax;
}

size_t MemoryStream::copyTo(Stream& stream) {
  // Threading note: The application has two threads: main and interrupt (Controller Timer). The interrupt produces
  // data, and main consumes it. The interrupt has priority, so _head won't change during this function's execution.
  // Main only modifies _tail. Thus, it's safe to access _head directly and modify _tail within this function.
  // However, _head can change during execution of this function (though it can never run past _tail), so capture a
  // copy so that results are consistent as the two chunks are computed.
  size_t head = _head;

  // Skip all the work if the buffer is empty
  if (available(head, _tail) == 0) {
    return 0;
  }

  // Compute the first chunk size; when head is bigger than tail, there is only one chunk from the tail to the head.
  // When the head is less than or equal to the tail, it means there is a wrap-around. So the first chunk is from the
  // tail to the end of the buffer. The buffer is full when the head and tail are equal.
  size_t firstChunkSize = head > _tail ? head - _tail - 1 : SIZE - _tail - 1;

  // Copy the first chunk into the given outgoing buffer
  if (firstChunkSize > 0) {
    size_t written = 0;
    do {
      written += stream.write(_buffer + _tail + 1 + written, firstChunkSize - written);
    } while (written < firstChunkSize);
  }

  // Advance and possibly wrap the tail
  _tail = (_tail + firstChunkSize) % SIZE;

  // The second chunk is only applicable when the head has wrapped around and is less than the tail (first chunk was
  // from the tail to the end of the buffer, second chunk is from the beginning of the buffer to the head).
  size_t secondChunkSize = head <= _tail ? head : 0U;

  // Copy the second chunk into the given outgoing buffer
  if (secondChunkSize > 0) {
    size_t written = 0;
    do {
      written += stream.write(_buffer + written, secondChunkSize - written);
    } while (written < secondChunkSize);
  }

  // Advance and possibly wrap the tail
  _tail = (_tail + secondChunkSize) % SIZE;

  return firstChunkSize + secondChunkSize;
}

size_t MemoryStream::write(uint8_t b) {
  size_t freeSpaceSize = SIZE - available() - 1;  //freeSpace();
  uint8_t ogHead = _head;
  if (freeSpaceSize > 0) {
    _buffer[_head] = b;
    _head = (_head + 1) % SIZE;
    return 1;
  }
  return 0;
}
int MemoryStream::available() {
  return available(_head, _tail);
}

int MemoryStream::read() {
  if (available() > 0) {
    int value = _buffer[_tail];
    _tail = (_tail + 1) % SIZE;
  }
}

int MemoryStream::peek() {
  if (available() > 0) {
    int value = _buffer[_tail];
    _tail = (_tail + 1) % SIZE;
  }
}

int MemoryStream::available(size_t head, size_t tail) {
  if (head > tail) {
    return head - tail - 1U;
  }
  return SIZE - tail - 1 + head;
}

int MemoryStream::freeSpace() {
  return SIZE - available() - 1;
}
