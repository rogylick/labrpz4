#include "lab4_testing/filter_node.hpp"

namespace lab4_testing {

FilterNode::FilterNode(double alpha, const rclcpp::NodeOptions & options)
: Node("low_pass_filter", options), filter_(alpha) {
  sub_raw_ = this->create_subscription<std_msgs::msg::Float64MultiArray>(
    "raw_data", 10,
    std::bind(&FilterNode::onRawData, this, std::placeholders::_1));

  pub_filtered_ = this->create_publisher<std_msgs::msg::Float64MultiArray>(
    "filtered_data", 10);

  RCLCPP_INFO(
    this->get_logger(),
    "Ready: raw_data -> filtered_data; alpha=%.2f", filter_.alpha());
}

void FilterNode::onRawData(const std_msgs::msg::Float64MultiArray::SharedPtr msg) {
  if (msg->data.empty()) {
    RCLCPP_WARN(this->get_logger(), "Received empty array, ignoring");
    return;
  }

  std_msgs::msg::Float64MultiArray out_msg;
  out_msg.data = filter_.filter(msg->data);
  pub_filtered_->publish(out_msg);

  RCLCPP_INFO(this->get_logger(), "Filtered %zu samples", out_msg.data.size());
}

}  // namespace lab4_testing
