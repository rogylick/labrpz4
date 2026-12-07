#include "lab4_testing/battery_monitor.hpp"

#include <chrono>
#include <cmath>

using namespace std::chrono_literals;

namespace lab4_testing {

BatteryMonitor::BatteryMonitor(
  std::shared_ptr<HardwareLogger> logger,
  const rclcpp::NodeOptions & options)
: Node("battery_monitor", options), logger_(std::move(logger)) {
  sub_voltage_ = this->create_subscription<std_msgs::msg::Float32>(
    "/battery_voltage", 10,
    std::bind(&BatteryMonitor::onVoltage, this, std::placeholders::_1));

  pub_emergency_ = this->create_publisher<std_msgs::msg::Bool>("/emergency_stop", 10);

  watchdog_timer_ = this->create_wall_timer(
    1000ms, std::bind(&BatteryMonitor::onWatchdogTick, this));

  srv_reset_ = this->create_service<std_srvs::srv::Trigger>(
    "/reset_fault",
    std::bind(&BatteryMonitor::onResetFault, this, std::placeholders::_1, std::placeholders::_2));
}

void BatteryMonitor::onVoltage(const std_msgs::msg::Float32::SharedPtr msg) {
  const float v = msg->data;
  if (!std::isfinite(v)) {
    has_fresh_safe_voltage_ = false;
    triggerFault("NON_FINITE_VOLTAGE", v);
    return;
  }

  missed_ticks_ = 0;
  last_voltage_ = v;

  if (v < min_voltage_) {
    has_fresh_safe_voltage_ = false;
    triggerFault("UNDER_VOLTAGE", v);
    return;
  }

  has_fresh_safe_voltage_ = true;
  if (!fault_active_) {
    logger_->setStatusLed(LedColor::GREEN);
    publishEmergency(false);
  }
}

void BatteryMonitor::onWatchdogTick() {
  ++missed_ticks_;
  if (missed_ticks_ >= max_missed_ticks_) {
    has_fresh_safe_voltage_ = false;
    triggerFault("SENSOR_TIMEOUT", 0.0f);
  }
}

void BatteryMonitor::onResetFault(
  const std::shared_ptr<std_srvs::srv::Trigger::Request>,
  std::shared_ptr<std_srvs::srv::Trigger::Response> res) {
  if (!has_fresh_safe_voltage_ || last_voltage_ < min_voltage_) {
    res->success = false;
    res->message = "Cannot reset fault without fresh safe voltage";
    return;
  }

  fault_active_ = false;
  missed_ticks_ = 0;
  logger_->setStatusLed(LedColor::GREEN);
  publishEmergency(false);
  res->success = true;
  res->message = "Fault cleared";
}

void BatteryMonitor::triggerFault(const std::string & reason, float voltage) {
  if (!fault_active_) {
    fault_active_ = true;
    logger_->logCriticalFault(reason, voltage);
    logger_->setStatusLed(LedColor::RED);
  }
  publishEmergency(true);
}

void BatteryMonitor::publishEmergency(bool stop) {
  std_msgs::msg::Bool msg;
  msg.data = stop;
  pub_emergency_->publish(msg);
}

}  // namespace lab4_testing
