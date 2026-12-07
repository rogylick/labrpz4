cmake_minimum_required(VERSION 3.16)
project(lab4_testing)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(std_srvs REQUIRED)

include_directories(include)

# Core filter library
add_library(low_pass_filter_lib
  src/low_pass_filter.cpp
)
target_include_directories(low_pass_filter_lib PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

# Executable 1: filter_node
add_executable(filter_node
  src/filter_node_main.cpp
  src/filter_node.cpp
)
target_link_libraries(filter_node low_pass_filter_lib)
ament_target_dependencies(filter_node rclcpp std_msgs)

# Executable 2: battery_monitor
add_executable(battery_monitor
  src/battery_monitor_main.cpp
  src/battery_monitor.cpp
)
ament_target_dependencies(battery_monitor rclcpp std_msgs std_srvs)

install(TARGETS
  low_pass_filter_lib
  filter_node
  battery_monitor
  DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY include/
  DESTINATION include
)

if(BUILD_TESTING)
  find_package(ament_cmake_gtest REQUIRED)
  find_package(ament_cmake_gmock REQUIRED)
  find_package(GTest REQUIRED)

  if(NOT TARGET GTest::gmock)
    add_library(gmock_shared SHARED
      /usr/src/googletest/googlemock/src/gmock-all.cc
    )
    target_include_directories(gmock_shared PUBLIC
      /usr/src/googletest/googlemock/include
      /usr/src/googletest/googletest/include
    )
    target_include_directories(gmock_shared PRIVATE
      /usr/src/googletest/googlemock
      /usr/src/googletest/googletest
    )
    target_link_libraries(gmock_shared PUBLIC GTest::gtest pthread)
    install(TARGETS gmock_shared DESTINATION lib)
    add_library(GTest::gmock ALIAS gmock_shared)
  endif()

  find_package(rtest REQUIRED)

  # 1. Pure C++ unit tests for LowPassFilter
  ament_add_gtest(test_low_pass_filter
    test/test_low_pass_filter.cpp
  )
  target_link_libraries(test_low_pass_filter low_pass_filter_lib)

  # 2. Death tests (separate binary without ROS 2 DDS threads)
  ament_add_gtest(test_filter_death
    test/test_filter_death.cpp
  )
  target_link_libraries(test_filter_death low_pass_filter_lib)

  # 3. ROS 2 node fixture tests (TEST_F with real topic pub/sub)
  ament_add_gtest(test_filter_node
    test/test_filter_node.cpp
    src/filter_node.cpp
  )
  target_link_libraries(test_filter_node low_pass_filter_lib)
  ament_target_dependencies(test_filter_node rclcpp std_msgs)

  # 4. Isolated ROS 2 node + GMock tests via rtest (single GTest instance)
  add_executable(test_battery_monitor
    test/test_main.cpp
    test/test_battery_monitor.cpp
    src/battery_monitor.cpp
  )
  ament_target_dependencies(test_battery_monitor
    rclcpp
    std_msgs
    std_srvs
    rtest
  )
  target_link_libraries(test_battery_monitor
    rtest::publisher_mock
    rtest::subscription_mock
    rtest::timer_mock
    rtest::service_mock
    GTest::gmock
    GTest::gtest
    pthread
  )
  ament_add_test(test_battery_monitor
    COMMAND "$<TARGET_FILE:test_battery_monitor>" "--gtest_output=xml:${AMENT_TEST_RESULTS_DIR}/${PROJECT_NAME}/test_battery_monitor.gtest.xml"
    RESULT_FILE "${AMENT_TEST_RESULTS_DIR}/${PROJECT_NAME}/test_battery_monitor.gtest.xml"
  )
endif()

ament_package()