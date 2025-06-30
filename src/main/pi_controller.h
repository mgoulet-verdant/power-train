#ifndef PI_CONTROLLER_H
#define PI_CONTROLLER_H

#include "Arduino.h"
#include "q.h"
#include "util.h"

// #define DIAG_PREFIX "PI: "
// #define DIAG_LVL DIAG_LVL_DEBUG
// // #define DIAG_BUFFER_MODE
// #include "diag.h"

class PiController {
public:
  PiController();

  enum class Saturation { None, Positive, Negative };

  void reset();

  int32_t compute(int32_t setpoint, int32_t actual);

  int32_t getError() const { return _error; }
  int32_t getLastError() const { return _lastError; }
  int32_t getIntegrator() const { return _integrator; }
  Saturation getSaturation() const { return _saturation; }
  int32_t getOutput() const { return _output; }

private:
  int32_t safeAdd(int32_t a, int32_t b);

  static constexpr Quple KpQuple = Quple(Q8(0.6), 8);
  static constexpr Quple KiQuple = Quple(Q20(.0), 20);

  // The base Q-value for the input data
  static constexpr Quple BaseQuple = Quple(Q0(1.0L), 8);

  static constexpr int32_t MaxOutput = Q8(0.5L) - 1;
  static constexpr int32_t MinOutput = Q8(-0.5L) + 1;

  int32_t _error = 0;
  int32_t _lastError = 0;
  int32_t _integrator = 0;
  int32_t _output = 0;
  Saturation _saturation = Saturation::None;
};

// #undef DIAG_PREFIX
// #undef DIAG_LVL

#endif // PI_CONTROLLER_H