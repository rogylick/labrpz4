#include "lab4_testing/low_pass_filter.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>

namespace lab4_testing {

LowPassFilter::LowPassFilter(double alpha) : alpha_(alpha) {
  if (!std::isfinite(alpha_) || alpha_ <= 0.0 || alpha_ > 1.0) {
    throw std::invalid_argument("alpha must be in (0, 1]");
  }
}

std::vector<double> LowPassFilter::filter(const std::vector<double> & input) const {
  if (input.empty()) {
    std::fprintf(stderr, "EMPTY_INPUT\n");
    std::fflush(stderr);
    std::abort();
  }

  for (double v : input) {
    if (!std::isfinite(v)) {
      std::fprintf(stderr, "NON_FINITE_INPUT\n");
      std::fflush(stderr);
      std::abort();
    }
  }

  std::vector<double> out(input.size());
  out[0] = input[0];
  for (std::size_t i = 1; i < input.size(); ++i) {
    out[i] = alpha_ * input[i] + (1.0 - alpha_) * out[i - 1];
  }
  return out;
}

}  // namespace lab4_testing
