#!/bin/bash

source ./FAST_LIO-ROS2/install/setup.bash
source ./ws_livox/install/setup.bash

ros2 launch ./ws_livox/src/livox_ros_driver2/launch_ROS2/rviz_MID360_launch.py 
ros2 launch fast_lio mapping.launch.py 
