/*
 * ESP32-CAM ROS2 Node
 * 
 * Author: VbsmRobotic
 * GitHub: https://github.com/VbsmRobotic/esp32_cam_ros2
 */

#ifndef ESP32_CAM_NODE_HPP
#define ESP32_CAM_NODE_HPP

#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/image.hpp>
#include <sensor_msgs/msg/camera_info.hpp>
#include <std_msgs/msg/string.hpp>
#include <cv_bridge/cv_bridge.h>
#include <image_transport/image_transport.h>

#include <string>
#include <memory>
#include <chrono>
#include <vector>
#include <opencv2/opencv.hpp>

namespace esp32_cam
{

class Esp32CamNode : public rclcpp::Node
{
public:
  explicit Esp32CamNode(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());
  ~Esp32CamNode();

private:
  // ROS2 Publishers and Subscribers
  std::shared_ptr<image_transport::ImageTransport> image_transport_;
  image_transport::Publisher image_pub_;
  rclcpp::Publisher<sensor_msgs::msg::CameraInfo>::SharedPtr camera_info_pub_;
  rclcpp::Publisher<std_msgs::msg::String>::SharedPtr status_pub_;
  
  // ROS2 Timers
  rclcpp::TimerBase::SharedPtr capture_timer_;
  rclcpp::TimerBase::SharedPtr status_timer_;
  
  // Parameters
  std::string camera_url_;
  std::string frame_id_;
  int image_width_;
  int image_height_;
  double fps_;
  int quality_;
  int brightness_;
  int contrast_;
  int saturation_;
  bool auto_exposure_;
  bool auto_white_balance_;
  std::string image_encoding_;
  
  // Internal state
  bool is_capturing_;
  bool is_connected_;
  std::chrono::steady_clock::time_point last_capture_time_;
  cv::VideoCapture cap_;
  
  // Camera info
  sensor_msgs::msg::CameraInfo camera_info_msg_;
  
  // Methods
  void declare_parameters();
  void load_parameters();
  void setup_ros2_interfaces();
  void initialize_camera();
  void capture_timer_callback();
  void status_timer_callback();
  void publish_image();
  void publish_camera_info();
  void publish_status();
  void setup_camera_info();
};

} // namespace esp32_cam

#endif // ESP32_CAM_NODE_HPP
