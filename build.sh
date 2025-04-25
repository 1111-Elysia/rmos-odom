#!/bin/bash

sudo rm -rf ./ws_livox/build ./ws_livox/install&
sudo rm -rf ./ws_livox/src/Livox-SDK2/build ./ws_livox/src/Livox-SDK2/install&
sudo rm -rf ./usb_com/build ./usb_com/install&
sudo rm -rf ./FAST_LIO-ROS2/build ./FAST_LIO/install

# sudo chmod 777 ./ws_livox/src/livox_ros_driver2/build.sh

# cd ./ws_livox/src/Livox-SDK2
# colcon build

# cd ../livox_ros_driver2
# ./build.sh humble

# cd ../../../FAST_LIO-ROS2
# colcon build 

# cd ../usb_com
# colcon build
