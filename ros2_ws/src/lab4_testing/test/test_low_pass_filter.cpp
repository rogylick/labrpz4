#include <gtest/gtest.h>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <vector>
#include "lab4_testing/low_pass_filter.hpp"

using lab4_testing::LowPassFilter;

TEST(LowPassFilterTest, PreservesConstantSignal) {
  LowPassFilter lpf(0.25);
  const std::vector<double> input = {5.0, 5.0, 5.0, 5.0};
  const auto out = lpf.filter(input);

  ASSERT_EQ(out.size(), input.size());
  for (std::size_t i = 0; i < out.size(); ++i) {
    EXPECT_NEAR(out[i], 5.0, 1e-9);
  }
}

TEST(LowPassFilterTest, ComputesKnownStepResponse) {
  LowPassFilter lpf(0.25);
  const std::vector<double> input = {0.0, 4.0, 4.0, 4.0};
  const auto out = lpf.filter(input);

  ASSERT_EQ(out.size(), 4u);
  EXPECT_NEAR(out[0], 0.0, 1e-9);
  EXPECT_NEAR(out[1], 1.0, 1e-9);
  EXPECT_NEAR(out[2], 1.75, 1e-9);
  EXPECT_NEAR(out[3], 2.3125, 1e-9);
}

TEST(LowPassFilterTest, AlphaOnePassesInputThrough) {
  LowPassFilter lpf(1.0);
  const std::vector<double> input = {-2.5, 0.0, 3.14, 10.0};
  const auto out = lpf.filter(input);

  ASSERT_EQ(out.size(), input.size());
  for (std::size_t i = 0; i < out.size(); ++i) {
    EXPECT_NEAR(out[i], input[i], 1e-9);
  }
}

TEST(LowPassFilterTest, AttenuatesResidualOscillation) {
  LowPassFilter lpf(0.25);
  std::vector<double> input(40);
  for (std::size_t i = 0; i < input.size(); ++i) {
    input[i] = (i % 2 == 0) ? 0.05 : -0.05;
  }

  const auto out = lpf.filter(input);
  ASSERT_EQ(out.size(), input.size());
  for (std::size_t i = 10; i < out.size(); ++i) {
    EXPECT_LT(std::abs(out[i]), 0.02);
  }
}

TEST(LowPassFilterTest, TreatsArraysAsIndependentRecords) {
  LowPassFilter lpf(0.25);
  const auto first = lpf.filter({100.0, 100.0, 100.0});
  const auto second = lpf.filter({0.0, 4.0, 4.0, 4.0});

  ASSERT_EQ(first.size(), 3u);
  ASSERT_EQ(second.size(), 4u);
  EXPECT_NEAR(second[0], 0.0, 1e-9);
  EXPECT_NEAR(second[1], 1.0, 1e-9);
  EXPECT_NEAR(second[2], 1.75, 1e-9);
  EXPECT_NEAR(second[3], 2.3125, 1e-9);
}

TEST(LowPassFilterTest, RejectsInvalidAlphaWithException) {
  EXPECT_THROW(LowPassFilter(0.0), std::invalid_argument);
  EXPECT_THROW(LowPassFilter(-0.5), std::invalid_argument);
  EXPECT_THROW(LowPassFilter(1.5), std::invalid_argument);
  EXPECT_THROW(LowPassFilter(std::numeric_limits<double>::quiet_NaN()), std::invalid_argument);
}
