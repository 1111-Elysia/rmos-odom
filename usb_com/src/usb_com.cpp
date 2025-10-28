#include <memory>
#include <rclcpp/rclcpp.hpp>
#include <nav_msgs/msg/odometry.hpp>
#include <geometry_msgs/msg/pose_stamped.hpp>
#include <Eigen/Geometry>

using std::placeholders::_1;

class OdomSub : public rclcpp::Node {
public:
    OdomSub()
    : Node("odom_sub") {
        slam_subscription_ = this->create_subscription<nav_msgs::msg::Odometry>(
            "/Odometry", 100, std::bind(&OdomSub::vins_callback, this, _1));
        px4_odom_subscription_ = this->create_subscription<nav_msgs::msg::Odometry>(
            "/mavros/local_position/odom", 10, std::bind(&OdomSub::px4_odom_callback, this, _1));
        vision_publisher_ = this->create_publisher<geometry_msgs::msg::PoseStamped>(
            "/mavros/vision_pose/pose", 10);
    }

private:
    //lidar
    void vins_callback(const nav_msgs::msg::Odometry::SharedPtr msg) {
        geometry_msgs::msg::PoseStamped vision;

        Eigen::Vector3d pose(
            msg->pose.pose.position.x,
            msg->pose.pose.position.y,
            msg->pose.pose.position.z
        );

        vision.pose.orientation.x = msg->pose.pose.orientation.x;
        vision.pose.orientation.y = msg->pose.pose.orientation.y;
        vision.pose.orientation.z = msg->pose.pose.orientation.z;
        vision.pose.orientation.w = msg->pose.pose.orientation.w;

        Eigen::Quaterniond eigen_quat(
            msg->pose.pose.orientation.w,
            msg->pose.pose.orientation.x,
            msg->pose.pose.orientation.y,
            msg->pose.pose.orientation.z
        );
        Eigen::Matrix3d ro_matrix = eigen_quat.toRotationMatrix();
        Eigen::Matrix3d ro_matrix_in = ro_matrix.inverse();
        Eigen::Vector3d res_pose = ro_matrix * pose;
        Eigen::Vector3d pingyi(-0.05 , 0 , 0.3);
        res_pose = res_pose - pingyi;
        res_pose = ro_matrix_in * res_pose;
        vision.pose.position.x = res_pose[0];
        vision.pose.position.y = res_pose[1];
        vision.pose.position.z = - res_pose[2];

        vision.header.stamp = this->now();

        if (abs(vision.pose.position.x) < 60 &&
            abs(vision.pose.position.y) < 60 &&
            abs(vision.pose.position.z) < 60) 
        {
            vision_publisher_->publish(vision);
            RCLCPP_INFO(this->get_logger(), "Published vision pose:\nPosition: [x: %.6f, y: %.6f, z: %.6f\n]",
                        vision.pose.position.x, vision.pose.position.y, vision.pose.position.z);
        } 
        else 
        {
            RCLCPP_WARN(this->get_logger(), "position warning: [x: %.6f, y: %.6f, z: %.6f\n]",
                        vision.pose.position.x, vision.pose.position.y, vision.pose.position.z);
        }
        
    }

    //px4
    void px4_odom_callback(const nav_msgs::msg::Odometry::SharedPtr msg) {
        geometry_msgs::msg::PoseStamped vision;

        vision.pose.position.x = msg->pose.pose.position.x;
        vision.pose.position.y = msg->pose.pose.position.y;
        vision.pose.position.z = - msg->pose.pose.position.z;

        vision.pose.orientation.x = msg->pose.pose.orientation.x;
        vision.pose.orientation.y = msg->pose.pose.orientation.y;
        vision.pose.orientation.z = msg->pose.pose.orientation.z;
        vision.pose.orientation.w = msg->pose.pose.orientation.w;

        vision.header.stamp = this->now();

        RCLCPP_INFO(this->get_logger(), "Published px4 pose:\nPosition: [x: %.6f, y: %.6f, z: %.6f]\n]",
                    vision.pose.position.x, vision.pose.position.y, vision.pose.position.z);
    }

    rclcpp::Subscription<nav_msgs::msg::Odometry>::SharedPtr slam_subscription_;
    rclcpp::Subscription<nav_msgs::msg::Odometry>::SharedPtr px4_odom_subscription_ ;
    rclcpp::Publisher<geometry_msgs::msg::PoseStamped>::SharedPtr vision_publisher_;
};

int main(int argc, char *argv[]) {
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<OdomSub>());
    rclcpp::shutdown();
    return 0;
}
