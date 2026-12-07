#include <gtest/gtest.h>
#include <limits>
#include <vector>
#include "lab4_testing/low_pass_filter.hpp"

using lab4_testing::LowPassFilter;

TEST(FilterDeathTest, EmptyArrayAborts) {
  LowPassFilter lpf(0.25);
  const std::vector<double> empty_vec{};
  EXPECT_DEATH(lpf.filter(empty_vec), "EMPTY_INPUT");
}

TEST(FilterDeathTest, NanArrayAborts) {
  LowPassFilter lpf(0.25);
  const std::vector<double> nan_vec{1.0, std::numeric_limits<double>::quiet_NaN(), 2.0};
  EXPECT_DEATH(lpf.filter(nan_vec), "NON_FINITE_INPUT");
}

TEST(FilterDeathTest, InfiniteArrayAborts) {
  LowPassFilter lpf(0.25);
  const std::vector<double> inf_vec{1.0, std::numeric_limits<double>::infinity(), 2.0};
  EXPECT_DEATH(lpf.filter(inf_vec), "NON_FINITE_INPUT");
}
