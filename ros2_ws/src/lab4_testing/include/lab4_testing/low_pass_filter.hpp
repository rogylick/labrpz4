#pragma once

#include <vector>

namespace lab4_testing {

class LowPassFilter {
public:
  explicit LowPassFilter(double alpha);

  std::vector<double> filter(const std::vector<double> & input) const;

  double alpha() const noexcept { return alpha_; }

private:
  double alpha_;
};

}  // namespace lab4_testing
