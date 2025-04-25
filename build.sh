sudo chmod 777 ./ws_livox/src/livox_ros_driver2/build.sh

cd ./ws_livox/src/Livox-SDK2
colcon build

cd ../livox_ros_driver2
./build.sh humble

cd ../../../FAST_LIO-ROS2
colcon build 

cd ../usb_com
colcon build
