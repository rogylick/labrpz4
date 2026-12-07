#pragma once

#include <memory>
#ifdef RTEST_ENABLE_MOCKS
#include <rtest/includes_mock.hpp>
#endif
#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/bool.hpp>
#include <std_msgs/msg/float32.hpp>
#include <std_srvs/srv/trigger.hpp>
#include "lab4_testing/hardware_logger.hpp"

namespace lab4_testing {

class BatteryMonitor : public rclcpp::Node {
public:
  BatteryMonitor(
    std::shared_ptr<HardwareLogger> logger,
    const rclcpp::NodeOptions & options = rclcpp::NodeOptions());

private:
  void onVoltage(const std_msgs::msg::Float32::SharedPtr msg);
  void onWatchdogTick();
  void onResetFault(
    const std::shared_ptr<std_srvs::srv::Trigger::Request> req,
    std::shared_ptr<std_srvs::srv::Trigger::Response> res);
  void triggerFault(const std::string & reason, float voltage);
  void publishEmergency(bool stop);

  std::shared_ptr<HardwareLogger> logger_;
  rclcpp::Subscription<std_msgs::msg::Float32>::SharedPtr sub_voltage_;
  rclcpp::Publisher<std_msgs::msg::Bool>::SharedPtr pub_emergency_;
  rclcpp::TimerBase::SharedPtr watchdog_timer_;
  rclcpp::Service<std_srvs::srv::Trigger>::SharedPtr srv_reset_;

  float min_voltage_{10.5f};
  int max_missed_ticks_{3};
  int missed_ticks_{0};
  float last_voltage_{0.0f};
  bool has_fresh_safe_voltage_{false};
  bool fault_active_{false};
};

}  // namespace lab4_testing
