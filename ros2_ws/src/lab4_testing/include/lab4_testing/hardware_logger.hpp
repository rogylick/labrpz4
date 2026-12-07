#pragma once

#include <string>

namespace lab4_testing {

enum LedColor : int {
  OFF = 0,
  GREEN = 1,
  YELLOW = 2,
  RED = 3
};

class HardwareLogger {
public:
  virtual ~HardwareLogger() = default;
  virtual void logCriticalFault(const std::string & reason, float voltage) = 0;
  virtual void setStatusLed(int color_code) = 0;
};

}  // namespace lab4_testing
