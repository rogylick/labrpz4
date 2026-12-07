#include <gtest/gtest.h>
#include <rtest/registry_cleaner.hpp>

#include <cstdio>
#include <cstdlib>

int main(int argc, char ** argv)
{
  ::testing::InitGoogleTest(&argc, argv);
  ::testing::UnitTest::GetInstance()->listeners().Append(
    new rtest::MockRegistryCleaner());
  const int result = RUN_ALL_TESTS();
  std::fflush(nullptr);
  std::_Exit(result);
}