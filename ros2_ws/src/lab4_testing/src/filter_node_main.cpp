#include <memory>
#include <rclcpp/rclcpp.hpp>
#include "lab4_testing/filter_node.hpp"

int main(int argc, char ** argv) {
  rclcpp::init(argc, argv);
  auto node = std::make_shared<lab4_testing::FilterNode>(0.25);
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
