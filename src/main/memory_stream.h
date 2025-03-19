#ifndef MEMORY_STREAM_H
#define MEMORY_STREAM_H

#include <Stream.h>

#define SIZE 256

class MemoryStream : public Stream {
public:
  MemoryStream();

  void dumpState();

  size_t read(char* buf, size_t bufSize);

  size_t copyTo(Stream& stream);

  virtual size_t write(uint8_t b);

  virtual int available();

  virtual int read();

  virtual int peek();

private:
  int available(size_t head, size_t tail);
  int freeSpace();


  char _buffer[SIZE];
  uint8_t _head;
  uint8_t _tail;
};

#endif  // MEMORY_STREAM_H