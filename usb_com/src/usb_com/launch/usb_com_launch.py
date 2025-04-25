from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
    return LaunchDescription([
        Node(
            package='usb_com',
            executable='usb_com',
            name='usb_com_node',
            output='screen',
            parameters=[]
        )
    ])
