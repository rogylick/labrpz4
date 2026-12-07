#!/usr/bin/env bash
set -euo pipefail

cd /ros2_ws
mkdir -p results

source /opt/ros/jazzy/setup.bash
export CMAKE_BUILD_PARALLEL_LEVEL=2

colcon build --symlink-install --parallel-workers 2 --cmake-args -DBUILD_TESTING=ON 2>&1 | tee results/build.log
source /ros2_ws/install/setup.bash

colcon test --packages-select lab4_testing --event-handlers console_direct+ --return-code-on-test-failure 2>&1 | tee results/tests.log
colcon test-result --verbose 2>&1 | tee results/test-result.log
