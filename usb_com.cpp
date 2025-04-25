#include <rclcpp/rclcpp.hpp>
#include <geometry_msgs/msg/pose_stamped.hpp>
#include <nav_msgs/msg/odometry.hpp>
#include <Eigen/Eigen>
#include <cmath>
#include <queue>

using std::placeholders::_1;

Eigen::Vector3d p_lidar_body, p_enu;
Eigen::Quaterniond q_mav;
Eigen::Quaterniond q_px4_odom;

class SlidingWindowAverage {
public:
    SlidingWindowAverage(int windowSize) : windowSize(windowSize), windowSum(0.0) {}

    double addData(double newData) {
        if (!dataQueue.empty() && fabs(newData - dataQueue.back()) > 0.01) {
            dataQueue = std::queue<double>();
            windowSum = 0.0;
            dataQueue.push(newData);
            windowSum += newData;
        } else {
            dataQueue.push(newData);
            windowSum += newData;
        }

        if (dataQueue.size() > windowSize) {
            windowSum -= dataQueue.front();
            dataQueue.pop();
        }
        windowAvg = windowSum / dataQueue.size();
        return windowAvg;
    }

    int get_size() const {
        return dataQueue.size();
    }

    double get_avg() const {
        return windowAvg;
    }

private:
    int windowSize;
    double windowSum;
    double windowAvg;
    std::queue<double> dataQueue;
};

class VinsToMavros : public rclcpp::Node {
public:
    VinsToMavros()
    : Node("vins_to_mavros"), swa(8), init_flag(false), init_yaw(0.0) {
        slam_subscription_ = this->create_subscription<nav_msgs::msg::Odometry>(
            "/Odometry", 100, std::bind(&VinsToMavros::vins_callback, this, _1));
        px4_odom_subscription_ = this->create_subscription<nav_msgs::msg::Odometry>(
            "/mavros/local_position/odom", 5, std::bind(&VinsToMavros::px4_odom_callback, this, _1));
        vision_publisher_ = this->create_publisher<geometry_msgs::msg::PoseStamped>(
            "/mavros/vision_pose/pose", 10);

        timer_ = this->create_wall_timer(
            std::chrono::milliseconds(50), std::bind(&VinsToMavros::publish_vision_pose, this));
    }

private:
    void vins_callback(const nav_msgs::msg::Odometry::SharedPtr msg) {
        p_lidar_body = Eigen::Vector3d(msg->pose.pose.position.x, msg->pose.pose.position.y, msg->pose.pose.position.z);
        q_mav = Eigen::Quaterniond(msg->pose.pose.orientation.w, msg->pose.pose.orientation.x, msg->pose.pose.orientation.y, msg->pose.pose.orientation.z);
    }

    void px4_odom_callback(const nav_msgs::msg::Odometry::SharedPtr msg) {
        q_px4_odom = Eigen::Quaterniond(msg->pose.pose.orientation.w, msg->pose.pose.orientation.x, msg->pose.pose.orientation.y, msg->pose.pose.orientation.z);
        swa.addData(fromQuaternion2yaw(q_px4_odom));
    }

    void publish_vision_pose() {
        if (swa.get_size() == swa_window_size && !init_flag) {
            init_yaw = swa.get_avg();
            init_flag = true;
            init_q = Eigen::AngleAxisd(init_yaw, Eigen::Vector3d::UnitZ()) *
                     Eigen::AngleAxisd(0.0, Eigen::Vector3d::UnitY()) *
                     Eigen::AngleAxisd(0.0, Eigen::Vector3d::UnitX());
        }

        if (init_flag) {
            geometry_msgs::msg::PoseStamped vision;
            p_enu = init_q * p_lidar_body;

            vision.pose.position.x = p_enu[0];
            vision.pose.position.y = p_enu[1];
            vision.pose.position.z = - p_enu[2];

            vision.pose.orientation.x = q_mav.x();
            vision.pose.orientation.y = q_mav.y();
            vision.pose.orientation.z = q_mav.z();
            vision.pose.orientation.w = q_mav.w();

            vision.header.stamp = this->now();
            vision_publisher_->publish(vision);

            RCLCPP_INFO(this->get_logger(), "\nposition in enu:\n   x: %.18f\n   y: %.18f\n   z: %.18f\norientation of lidar:\n   x: %.18f\n   y: %.18f\n   z: %.18f\n   w: %.18f",
                        p_enu[0], p_enu[1], p_enu[2], q_mav.x(), q_mav.y(), q_mav.z(), q_mav.w());
        }
    }

    double fromQuaternion2yaw(Eigen::Quaterniond q) {
        double yaw = atan2(2 * (q.x() * q.y() + q.w() * q.z()), q.w() * q.w() + q.x() * q.x() - q.y() * q.y() - q.z() * q.z());
        return yaw;
    }

    rclcpp::Subscription<nav_msgs::msg::Odometry>::SharedPtr slam_subscription_;
    rclcpp::Subscription<nav_msgs::msg::Odometry>::SharedPtr px4_odom_subscription_;
    rclcpp::Publisher<geometry_msgs::msg::PoseStamped>::SharedPtr vision_publisher_;
    rclcpp::TimerBase::SharedPtr timer_;

    SlidingWindowAverage swa;
    const int swa_window_size = 8;
    double init_yaw;
    bool init_flag;
    Eigen::Quaterniond init_q;
};

int main(int argc, char **argv) {
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<VinsToMavros>());
    rclcpp::shutdown();
    return 0;
}