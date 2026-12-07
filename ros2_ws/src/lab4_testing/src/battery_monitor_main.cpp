#include <iostream>
#include <memory>
#include <rclcpp/rclcpp.hpp>
#include "lab4_testing/battery_monitor.hpp"

class ConsoleHardwareLogger : public lab4_testing::HardwareLogger {
public:
  void logCriticalFault(const std::string & reason, float voltage) override {
    std::cerr << "[HW CRITICAL FAULT] reason=" << reason
              << " voltage=" << voltage << " V\n";
  }

  void setStatusLed(int color_code) override {
    std::cout << "[HW LED] color_code=" << color_code << "\n";
  }
};

int main(int argc, char ** argv) {
  rclcpp::init(argc, argv);
  auto logger = std::make_shared<ConsoleHardwareLogger>();
  auto node = std::make_shared<lab4_testing::BatteryMonitor>(logger);
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
