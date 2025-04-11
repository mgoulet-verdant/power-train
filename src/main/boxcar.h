template <typename T, size_t S> class BoxcarFilter {
public:
  void reset(T initialValue = T()) {
    for (size_t i = 0; i < S; i++) {
      _buffer[i] = initialValue;
    }
    _head = 0;
    _count = 0;
  }

  void add(T item) {
    _buffer[_head] = item;
    _head = (_head + 1) % S;
  }

  T getAverage() {
    T sum = 0;
    for (size_t i = 0; i < _count; i++) {
      sum += _buffer[i];
    }
    return sum / S;
  }

private:
  T _buffer[S] = {T()};
  size_t _head = 0;
  size_t _count = 0;
};