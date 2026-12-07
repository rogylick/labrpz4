#pragma once

#include <memory>
#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/float64_multi_array.hpp>
#include "lab4_testing/low_pass_filter.hpp"

namespace lab4_testing {

class FilterNode : public rclcpp::Node {
public:
  explicit FilterNode(
    double alpha = 0.25,
    const rclcpp::NodeOptions & options = rclcpp::NodeOptions());

private:
  void onRawData(const std_msgs::msg::Float64MultiArray::SharedPtr msg);

  LowPassFilter filter_;
  rclcpp::Subscription<std_msgs::msg::Float64MultiArray>::SharedPtr sub_raw_;
  rclcpp::Publisher<std_msgs::msg::Float64MultiArray>::SharedPtr pub_filtered_;
};

}  // namespace lab4_testing
