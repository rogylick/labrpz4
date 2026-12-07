#include <rtest/includes_mock.hpp>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <cstdlib>
#include <limits>
#include <memory>
#include <string>
#include <vector>

#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/bool.hpp>
#include <std_msgs/msg/float32.hpp>
#include <std_srvs/srv/trigger.hpp>

#include "lab4_testing/battery_monitor.hpp"
#include "lab4_testing/hardware_logger.hpp"

using ::testing::_;
using ::testing::StrictMock;
using lab4_testing::BatteryMonitor;
using lab4_testing::HardwareLogger;
using lab4_testing::LedColor;

class MockHardwareLogger : public HardwareLogger {
public:
  MOCK_METHOD(void, logCriticalFault, (const std::string & reason, float voltage), (override));
  MOCK_METHOD(void, setStatusLed, (int color_code), (override));
};

class BatteryMonitorTest : public ::testing::Test {
protected:
  void SetUp() override {
    static std::atomic<int> domain_offset{0};
    const int domain_id = 150 + (domain_offset++ % 8);
    setenv("ROS_DOMAIN_ID", std::to_string(domain_id).c_str(), 1);

    rclcpp::init(0, nullptr);
    mock_logger_ = std::make_shared<StrictMock<MockHardwareLogger>>();
    node_ = std::make_shared<BatteryMonitor>(mock_logger_);

    sub_voltage_ = rtest::findSubscription<std_msgs::msg::Float32>(node_, "/battery_voltage");
    pub_emergency_ = rtest::findPublisher<std_msgs::msg::Bool>(node_, "/emergency_stop");
    auto timers = rtest::findTimers(node_);
    srv_reset_ = rtest::findService<std_srvs::srv::Trigger>(node_, "/reset_fault");

    ASSERT_NE(sub_voltage_, nullptr);
    ASSERT_NE(pub_emergency_, nullptr);
    ASSERT_EQ(timers.size(), 1u);
    watchdog_timer_ = timers[0];
    ASSERT_NE(watchdog_timer_, nullptr);
    ASSERT_NE(srv_reset_, nullptr);
  }

  void TearDown() override {
    srv_reset_.reset();
    watchdog_timer_.reset();
    pub_emergency_.reset();
    sub_voltage_.reset();
    node_.reset();
    mock_logger_.reset();
    if (rclcpp::ok()) {
      rclcpp::shutdown();
    }
  }

  void sendVoltage(float value) {
    auto msg = std::make_shared<std_msgs::msg::Float32>();
    msg->data = value;
    sub_voltage_->handle_message(msg);
  }

  void callResetService(bool & out_success, std::string & out_message) {
    auto header = std::make_shared<rmw_request_id_t>();
    auto req = std::make_shared<std_srvs::srv::Trigger::Request>();
    EXPECT_CALL(*srv_reset_, send_response(_, _))
      .Times(1)
      .WillOnce([&](const rmw_request_id_t &, const std_srvs::srv::Trigger::Response & res) {
        out_success = res.success;
        out_message = res.message;
      });
    srv_reset_->handle_request(header, req);
  }

  std::shared_ptr<StrictMock<MockHardwareLogger>> mock_logger_;
  std::shared_ptr<BatteryMonitor> node_;
  std::shared_ptr<rclcpp::Subscription<std_msgs::msg::Float32>> sub_voltage_;
  std::shared_ptr<rtest::PublisherMock<std_msgs::msg::Bool>> pub_emergency_;
  std::shared_ptr<rclcpp::TimerBase> watchdog_timer_;
  std::shared_ptr<rtest::ServiceMock<std_srvs::srv::Trigger>> srv_reset_;
};

// Scenario 1: Normal mode (12.4 V)
TEST_F(BatteryMonitorTest, NormalVoltageSetsGreenAndPublishesFalse) {
  EXPECT_CALL(*mock_logger_, setStatusLed(LedColor::GREEN)).Times(1);
  EXPECT_CALL(*mock_logger_, logCriticalFault(_, _)).Times(0);

  std::vector<bool> published_stops;
  ON_CALL(*pub_emergency_, publish(_))
    .WillByDefault([&](const std_msgs::msg::Bool & msg) {
      published_stops.push_back(msg.data);
    });

  sendVoltage(12.4f);

  for (bool stop : published_stops) {
    EXPECT_FALSE(stop);
  }
}

// Scenario 2: Under-voltage protection (9.8 V)
TEST_F(BatteryMonitorTest, UnderVoltageLogsExactlyOnceAndStops) {
  EXPECT_CALL(*mock_logger_, logCriticalFault("UNDER_VOLTAGE", 9.8f)).Times(1);
  EXPECT_CALL(*mock_logger_, setStatusLed(LedColor::RED)).Times(1);

  bool last_stop = false;
  EXPECT_CALL(*pub_emergency_, publish(_))
    .Times(2)
    .WillRepeatedly([&](const std_msgs::msg::Bool & msg) {
      last_stop = msg.data;
    });

  sendVoltage(9.8f);
  sendVoltage(9.5f);  // Repeated low voltage must not duplicate critical fault log
  EXPECT_TRUE(last_stop);
}

// Scenario 3: Watchdog timeout on 3rd missing tick (1 Hz)
TEST_F(BatteryMonitorTest, WatchdogStopsOnThirdMissingTick) {
  EXPECT_CALL(*mock_logger_, logCriticalFault("SENSOR_TIMEOUT", 0.0f)).Times(1);
  EXPECT_CALL(*mock_logger_, setStatusLed(LedColor::RED)).Times(1);

  bool last_stop = false;
  EXPECT_CALL(*pub_emergency_, publish(_))
    .Times(2)
    .WillRepeatedly([&](const std_msgs::msg::Bool & msg) {
      last_stop = msg.data;
    });

  watchdog_timer_->execute_callback(nullptr);  // tick 1
  watchdog_timer_->execute_callback(nullptr);  // tick 2
  watchdog_timer_->execute_callback(nullptr);  // tick 3 -> fault
  watchdog_timer_->execute_callback(nullptr);  // tick 4 -> no duplicate log
  EXPECT_TRUE(last_stop);
}

// Scenario 4: Reset fault via /reset_fault service after fresh safe voltage (12.0 V)
TEST_F(BatteryMonitorTest, ResetFaultSucceedsAfterFreshSafeVoltage) {
  {
    ::testing::InSequence seq;
    EXPECT_CALL(*mock_logger_, logCriticalFault("UNDER_VOLTAGE", 9.8f)).Times(1);
    EXPECT_CALL(*mock_logger_, setStatusLed(LedColor::RED)).Times(1);
    EXPECT_CALL(*mock_logger_, setStatusLed(LedColor::GREEN)).Times(1);
  }

  std::vector<bool> stops;
  ON_CALL(*pub_emergency_, publish(_))
    .WillByDefault([&](const std_msgs::msg::Bool & msg) {
      stops.push_back(msg.data);
    });

  sendVoltage(9.8f);
  sendVoltage(12.0f);  // Safe voltage alone does not clear latched fault

  bool success = false;
  std::string message;
  callResetService(success, message);

  EXPECT_TRUE(success);
  ASSERT_FALSE(stops.empty());
  EXPECT_FALSE(stops.back());
}

// Additional test 5: Reject reset when voltage is still low
TEST_F(BatteryMonitorTest, ResetFaultRejectedWhileUnderVoltage) {
  EXPECT_CALL(*mock_logger_, logCriticalFault("UNDER_VOLTAGE", 9.8f)).Times(1);
  EXPECT_CALL(*mock_logger_, setStatusLed(LedColor::RED)).Times(1);
  ON_CALL(*pub_emergency_, publish(_)).WillByDefault(::testing::Return());

  sendVoltage(9.8f);

  bool success = true;
  std::string message;
  callResetService(success, message);

  EXPECT_FALSE(success);
}

// Additional test 6: Boundary threshold voltage 10.5 V is treated as safe
TEST_F(BatteryMonitorTest, BoundaryVoltage10Point5IsSafe) {
  EXPECT_CALL(*mock_logger_, setStatusLed(LedColor::GREEN)).Times(1);
  ON_CALL(*pub_emergency_, publish(_)).WillByDefault(::testing::Return());

  sendVoltage(10.5f);
}

// Additional test 7: Non-finite voltage triggers immediate fault
TEST_F(BatteryMonitorTest, NonFiniteVoltageTriggersFault) {
  EXPECT_CALL(*mock_logger_, logCriticalFault("NON_FINITE_VOLTAGE", _)).Times(1);
  EXPECT_CALL(*mock_logger_, setStatusLed(LedColor::RED)).Times(1);
  ON_CALL(*pub_emergency_, publish(_)).WillByDefault(::testing::Return());

  sendVoltage(std::numeric_limits<float>::quiet_NaN());
}

// Additional test 8: Fresh voltage resets watchdog counter
TEST_F(BatteryMonitorTest, FreshVoltageResetsWatchdogCounter) {
  EXPECT_CALL(*mock_logger_, setStatusLed(LedColor::GREEN)).Times(1);
  EXPECT_CALL(*mock_logger_, logCriticalFault(_, _)).Times(0);
  ON_CALL(*pub_emergency_, publish(_)).WillByDefault(::testing::Return());

  watchdog_timer_->execute_callback(nullptr);
  watchdog_timer_->execute_callback(nullptr);
  sendVoltage(12.2f);
  watchdog_timer_->execute_callback(nullptr);
  watchdog_timer_->execute_callback(nullptr);
}