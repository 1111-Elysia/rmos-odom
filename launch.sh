#!/bin/bash

dir=$(cd "$(dirname "$0")" && pwd)

# 加载 ROS 2 环境变量
source /opt/ros/humble/setup.bash
source ${dir}/FAST_LIO-ROS2/install/setup.bash
source ${dir}/ws_livox/install/setup.bash
source ${dir}/usb_com/install/setup.bash
source ${dir}/ekf_quat_pose/install/setup.bash


# 设置设备权限
sudo chmod 777 /dev/ttyUSB0
sudo chmod 777 /dev/ttyUSB1



# 启动 ROS 2 节点（
gnome-terminal -- ros2 launch ${dir}/ws_livox/src/livox_ros_driver2/launch_ROS2/msg_MID360_launch.py &
# sleep 3
gnome-terminal -- ros2 launch ${dir}/FAST_LIO-ROS2/launch/mapping.launch.py &
# sleep 3
# gnome-terminal -- ros2 launch ekf_bringup ekf_quat_lidar.launch.py 
gnome-terminal -- ros2 launch ${dir}/usb_com/launch/usb_com_launch.py &
# sleep 3
# 启动 MAVROS
gnome-terminal -- ros2 launch mavros px4.launch fcu_url:="/dev/ttyUSB0:115200"

gnome-terminal -- ros2 bag record -o "my_bag_$(date +%Y%m%d_%H%M%S)" /livox/lidar /livox/imu /Odometry /mavros/vision_pose/pose
