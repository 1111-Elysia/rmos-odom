#include <memory>
#include <rclcpp/rclcpp.hpp>
#include <nav_msgs/msg/odometry.hpp>
#include <geometry_msgs/msg/pose_stamped.hpp>

using std::placeholders::_1;

class OdomSub : public rclcpp::Node {
public:
    OdomSub()
    : Node("odom_sub") {
        slam_subscription_ = this->create_subscription<nav_msgs::msg::Odometry>(
            "/Odometry", 100, std::bind(&OdomSub::vins_callback, this, _1));
        vision_publisher_ = this->create_publisher<geometry_msgs::msg::PoseStamped>(
            "/mavros/vision_pose/pose", 10);
    }

private:
    void vins_callback(const nav_msgs::msg::Odometry::SharedPtr msg) {
        geometry_msgs::msg::PoseStamped vision;

        vision.pose.position.x = msg->pose.pose.position.x;
        vision.pose.position.y = msg->pose.pose.position.y;
        vision.pose.position.z = - msg->pose.pose.position.z;

        vision.pose.orientation.x = msg->pose.pose.orientation.x;
        vision.pose.orientation.y = msg->pose.pose.orientation.y;
        vision.pose.orientation.z = msg->pose.pose.orientation.z;
        vision.pose.orientation.w = msg->pose.pose.orientation.w;

        vision.header.stamp = this->now();
        vision_publisher_->publish(vision);

        RCLCPP_INFO(this->get_logger(), "Published vision pose:\nPosition: [x: %.6f, y: %.6f, z: %.6f]\nOrientation: [x: %.6f, y: %.6f, z: %.6f, w: %.6f]",
                    vision.pose.position.x, vision.pose.position.y, vision.pose.position.z,
                    vision.pose.orientation.x, vision.pose.orientation.y, vision.pose.orientation.z, vision.pose.orientation.w);
    }

    rclcpp::Subscription<nav_msgs::msg::Odometry>::SharedPtr slam_subscription_;
    rclcpp::Publisher<geometry_msgs::msg::PoseStamped>::SharedPtr vision_publisher_;
};

int main(int argc, char *argv[]) {
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<OdomSub>());
    rclcpp::shutdown();
    return 0;
}