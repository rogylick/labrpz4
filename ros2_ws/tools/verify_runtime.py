#!/usr/bin/env python3
import os
import signal
import subprocess
import sys
import time

import rclpy
from rclpy.node import Node
from std_msgs.msg import Bool, Float32, Float64MultiArray
from std_srvs.srv import Trigger


class RuntimeVerifier(Node):
    def __init__(self):
        super().__init__("lab4_runtime_verifier")
        self.filtered_msgs = []
        self.emergency_msgs = []

        self.pub_raw = self.create_publisher(Float64MultiArray, "/raw_data", 10)
        self.sub_filtered = self.create_subscription(
            Float64MultiArray, "/filtered_data",
            lambda msg: self.filtered_msgs.append(list(msg.data)), 10
        )

        self.pub_voltage = self.create_publisher(Float32, "/battery_voltage", 10)
        self.sub_emergency = self.create_subscription(
            Bool, "/emergency_stop",
            lambda msg: self.emergency_msgs.append(bool(msg.data)), 10
        )
        self.cli_reset = self.create_client(Trigger, "/reset_fault")

    def spin_until(self, predicate, timeout=4.0):
        deadline = time.monotonic() + timeout
        while time.monotonic() < deadline:
            rclpy.spin_once(self, timeout_sec=0.05)
            if predicate():
                return True
        return predicate()


def main():
    env = os.environ.copy()
    env["ROS_DOMAIN_ID"] = "188"
    os.environ["ROS_DOMAIN_ID"] = "188"

    p_filter = subprocess.Popen(
        ["ros2", "run", "lab4_testing", "filter_node"],
        env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL
    )
    p_battery = subprocess.Popen(
        ["ros2", "run", "lab4_testing", "battery_monitor"],
        env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL
    )

    rclpy.init()
    node = RuntimeVerifier()

    try:
        assert node.spin_until(
            lambda: node.pub_raw.get_subscription_count() > 0
            and node.pub_voltage.get_subscription_count() > 0
            and node.cli_reset.wait_for_service(timeout_sec=0.1),
            timeout=6.0,
        ), "Nodes failed to start"

        # 1. Filter check
        raw = Float64MultiArray(data=[0.0, 4.0, 4.0, 4.0])
        node.pub_raw.publish(raw)
        assert node.spin_until(lambda: len(node.filtered_msgs) >= 1), "No filtered output"
        got = node.filtered_msgs[-1]
        exp = [0.0, 1.0, 1.75, 2.3125]
        assert all(abs(a - b) < 1e-6 for a, b in zip(got, exp)), f"Unexpected filter: {got}"
        print("[PASS] Filter: [0, 4, 4, 4] -> [0, 1, 1.75, 2.3125]", flush=True)

        # 2. Battery 12.4 V
        node.emergency_msgs.clear()
        node.pub_voltage.publish(Float32(data=12.4))
        assert node.spin_until(lambda: len(node.emergency_msgs) >= 1 and node.emergency_msgs[-1] is False)
        print("[PASS] Battery 12.4 V: GREEN, emergency_stop=false", flush=True)

        # 3. Battery 9.8 V
        node.emergency_msgs.clear()
        node.pub_voltage.publish(Float32(data=9.8))
        assert node.spin_until(lambda: len(node.emergency_msgs) >= 1 and node.emergency_msgs[-1] is True)
        print("[PASS] Battery 9.8 V: UNDER_VOLTAGE, emergency_stop=true", flush=True)

        # 4. Fresh 12.0 V + /reset_fault
        node.pub_voltage.publish(Float32(data=12.0))
        node.spin_until(lambda: False, timeout=0.2)
        node.emergency_msgs.clear()
        fut = node.cli_reset.call_async(Trigger.Request())
        assert node.spin_until(lambda: fut.done()), "Reset service timeout"
        assert fut.result().success is True
        assert node.spin_until(lambda: len(node.emergency_msgs) >= 1 and node.emergency_msgs[-1] is False)
        print("[PASS] Fresh 12.0 V + reset_fault: success=true, emergency_stop=false", flush=True)

        # 5. Watchdog timeout (3 ticks at 1 Hz) + stale reset rejected
        node.emergency_msgs.clear()
        assert node.spin_until(
            lambda: len(node.emergency_msgs) >= 1 and node.emergency_msgs[-1] is True,
            timeout=4.5
        ), "Watchdog did not trigger"
        fut2 = node.cli_reset.call_async(Trigger.Request())
        assert node.spin_until(lambda: fut2.done()), "Second reset timeout"
        assert fut2.result().success is False
        print("[PASS] Watchdog: SENSOR_TIMEOUT after 3 missing ticks; stale reset rejected", flush=True)

        print("ALL PASS: 5 runtime scenarios", flush=True)
    finally:
        node.destroy_node()
        rclpy.shutdown()
        for p in (p_filter, p_battery):
            p.send_signal(signal.SIGINT)
            try:
                p.wait(timeout=2.0)
            except subprocess.TimeoutExpired:
                p.kill()


if __name__ == "__main__":
    sys.exit(main() or 0)
