#include <gtest/gtest.h>
#include <unistd.h>
#include <atomic>
#include <chrono>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/float64_multi_array.hpp>
#include "lab4_testing/filter_node.hpp"

using namespace std::chrono_literals;

class FilterNodeTest : public ::testing::Test {
protected:
  void SetUp() override {
    static std::atomic<int> run_counter{0};
    const int id = ++run_counter;
    ns_ = "/lab4_filter_" + std::to_string(getpid()) + "_" + std::to_string(id);

    rclcpp::init(0, nullptr);

    rclcpp::NodeOptions opts;
    opts.arguments({"--ros-args", "-r", "__ns:=" + ns_});
    filter_node_ = std::make_shared<lab4_testing::FilterNode>(0.25, opts);

    rclcpp::NodeOptions tester_opts;
    tester_opts.arguments({"--ros-args", "-r", "__ns:=" + ns_});
    tester_node_ = std::make_shared<rclcpp::Node>("filter_tester", tester_opts);

    pub_raw_ = tester_node_->create_publisher<std_msgs::msg::Float64MultiArray>("raw_data", 10);
    sub_filtered_ = tester_node_->create_subscription<std_msgs::msg::Float64MultiArray>(
      "filtered_data", 10,
      [this](const std_msgs::msg::Float64MultiArray::SharedPtr msg) {
        received_.push_back(msg->data);
      });

    executor_ = std::make_shared<rclcpp::executors::SingleThreadedExecutor>();
    executor_->add_node(filter_node_);
    executor_->add_node(tester_node_);

    const auto deadline = std::chrono::steady_clock::now() + 2s;
    while (std::chrono::steady_clock::now() < deadline &&
           (pub_raw_->get_subscription_count() == 0 || sub_filtered_->get_publisher_count() == 0)) {
      executor_->spin_some(10ms);
      std::this_thread::sleep_for(5ms);
    }
  }

  void TearDown() override {
    executor_.reset();
    pub_raw_.reset();
    sub_filtered_.reset();
    tester_node_.reset();
    filter_node_.reset();
    if (rclcpp::ok()) {
      rclcpp::shutdown();
    }
  }

  bool waitForMessages(std::size_t expected_count, std::chrono::milliseconds timeout = 2000ms) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (std::chrono::steady_clock::now() < deadline) {
      executor_->spin_some(10ms);
      if (received_.size() >= expected_count) {
        return true;
      }
      std::this_thread::sleep_for(5ms);
    }
    return received_.size() >= expected_count;
  }

  std::string ns_;
  std::shared_ptr<lab4_testing::FilterNode> filter_node_;
  std::shared_ptr<rclcpp::Node> tester_node_;
  rclcpp::Publisher<std_msgs::msg::Float64MultiArray>::SharedPtr pub_raw_;
  rclcpp::Subscription<std_msgs::msg::Float64MultiArray>::SharedPtr sub_filtered_;
  std::shared_ptr<rclcpp::executors::SingleThreadedExecutor> executor_;
  std::vector<std::vector<double>> received_;
};

TEST_F(FilterNodeTest, PublishesExpectedFilteredArray) {
  std_msgs::msg::Float64MultiArray msg;
  msg.data = {0.0, 4.0, 4.0, 4.0};
  pub_raw_->publish(msg);

  ASSERT_TRUE(waitForMessages(1));
  ASSERT_EQ(received_[0].size(), 4u);
  EXPECT_NEAR(received_[0][0], 0.0, 1e-9);
  EXPECT_NEAR(received_[0][1], 1.0, 1e-9);
  EXPECT_NEAR(received_[0][2], 1.75, 1e-9);
  EXPECT_NEAR(received_[0][3], 2.3125, 1e-9);
}

TEST_F(FilterNodeTest, PublishesMultipleIndependentArrays) {
  std_msgs::msg::Float64MultiArray m1;
  m1.data = {10.0, 10.0, 10.0};
  pub_raw_->publish(m1);
  ASSERT_TRUE(waitForMessages(1));

  std_msgs::msg::Float64MultiArray m2;
  m2.data = {0.0, 4.0};
  pub_raw_->publish(m2);
  ASSERT_TRUE(waitForMessages(2));

  ASSERT_EQ(received_[1].size(), 2u);
  EXPECT_NEAR(received_[1][0], 0.0, 1e-9);
  EXPECT_NEAR(received_[1][1], 1.0, 1e-9);
}
