/*
 * ESP32-CAM ROS2 Node Implementation
 * 
 * Author: VbsmRobotic
 * GitHub: https://github.com/VbsmRobotic/esp32_cam_ros2
 */

#include "esp32_cam/esp32_cam_node.hpp"
#include <sensor_msgs/msg/image.hpp>
#include <sensor_msgs/msg/camera_info.hpp>
#include <std_msgs/msg/string.hpp>
#include <cv_bridge/cv_bridge.h>
#include <image_transport/image_transport.h>
#include <chrono>
#include <opencv2/opencv.hpp>

namespace esp32_cam
{

Esp32CamNode::Esp32CamNode(const rclcpp::NodeOptions & options)
: rclcpp::Node("esp32_cam_node", options), is_capturing_(false), is_connected_(false)
{
    RCLCPP_INFO(this->get_logger(), "Initializing ESP32-CAM Node");
    
    // Declare and load parameters
    declare_parameters();
    load_parameters();
    
    // Setup ROS2 interfaces
    setup_ros2_interfaces();
    
    // Initialize camera
    initialize_camera();
    
    RCLCPP_INFO(this->get_logger(), "ESP32-CAM Node initialized successfully");
}

Esp32CamNode::~Esp32CamNode()
{
    RCLCPP_INFO(this->get_logger(), "Shutting down ESP32-CAM Node");
    
    // Stop capturing and disconnect
    if (is_capturing_ && cap_.isOpened()) {
        cap_.release();
    }
}

void Esp32CamNode::declare_parameters()
{
    // Camera connection parameters
    this->declare_parameter("camera_url", "http://192.168.1.100:81/stream");
    this->declare_parameter("frame_id", "camera");
    
    // Image parameters
    this->declare_parameter("image_width", 640);
    this->declare_parameter("image_height", 480);
    this->declare_parameter("fps", 30.0);
    this->declare_parameter("quality", 10);
    this->declare_parameter("image_encoding", "bgr8");
    
    // Camera settings
    this->declare_parameter("brightness", 0);
    this->declare_parameter("contrast", 0);
    this->declare_parameter("saturation", 0);
    this->declare_parameter("auto_exposure", true);
    this->declare_parameter("auto_white_balance", true);
}

void Esp32CamNode::load_parameters()
{
    camera_url_ = this->get_parameter("camera_url").as_string();
    frame_id_ = this->get_parameter("frame_id").as_string();
    image_width_ = this->get_parameter("image_width").as_int();
    image_height_ = this->get_parameter("image_height").as_int();
    fps_ = this->get_parameter("fps").as_double();
    quality_ = this->get_parameter("quality").as_int();
    image_encoding_ = this->get_parameter("image_encoding").as_string();
    brightness_ = this->get_parameter("brightness").as_int();
    contrast_ = this->get_parameter("contrast").as_int();
    saturation_ = this->get_parameter("saturation").as_int();
    auto_exposure_ = this->get_parameter("auto_exposure").as_bool();
    auto_white_balance_ = this->get_parameter("auto_white_balance").as_bool();
    
    RCLCPP_INFO(this->get_logger(), "Parameters loaded:");
    RCLCPP_INFO(this->get_logger(), "  Camera URL: %s", camera_url_.c_str());
    RCLCPP_INFO(this->get_logger(), "  Frame ID: %s", frame_id_.c_str());
    RCLCPP_INFO(this->get_logger(), "  Image Size: %dx%d", image_width_, image_height_);
    RCLCPP_INFO(this->get_logger(), "  FPS: %.1f", fps_);
    RCLCPP_INFO(this->get_logger(), "  Quality: %d", quality_);
}

void Esp32CamNode::setup_ros2_interfaces()
{
    // Create publishers directly without image_transport for now
    camera_info_pub_ = this->create_publisher<sensor_msgs::msg::CameraInfo>(
        "camera_info", rclcpp::QoS(1).reliable());
    status_pub_ = this->create_publisher<std_msgs::msg::String>(
        "esp32_cam/status", rclcpp::QoS(1).reliable());
    
    // Create image publisher directly
    image_pub_ = this->create_publisher<sensor_msgs::msg::Image>(
        "image_raw", rclcpp::QoS(1).reliable());
    
    // Setup camera info
    setup_camera_info();
    
    // Create timers
    auto capture_period = std::chrono::milliseconds(
        static_cast<int>(1000.0 / fps_));
    capture_timer_ = this->create_wall_timer(
        capture_period, std::bind(&Esp32CamNode::capture_timer_callback, this));
    
    status_timer_ = this->create_wall_timer(
        std::chrono::seconds(1), 
        std::bind(&Esp32CamNode::status_timer_callback, this));
    
    RCLCPP_INFO(this->get_logger(), "ROS2 interfaces setup complete");
}

void Esp32CamNode::initialize_camera()
{
    RCLCPP_INFO(this->get_logger(), "Initializing ESP32-CAM...");
    RCLCPP_INFO(this->get_logger(), "ESP32-CAM running on ROS 2 package esp32_cam");
    
    // Open camera stream
    cap_.open(camera_url_);
    
    if (!cap_.isOpened()) {
        RCLCPP_ERROR(this->get_logger(), "Failed to open camera stream: %s", camera_url_.c_str());
        return;
    }
    
    is_connected_ = true;
    RCLCPP_INFO(this->get_logger(), "Connected to ESP32-CAM at %s", camera_url_.c_str());
    
    // Set camera properties
    cap_.set(cv::CAP_PROP_FRAME_WIDTH, image_width_);
    cap_.set(cv::CAP_PROP_FRAME_HEIGHT, image_height_);
    cap_.set(cv::CAP_PROP_FPS, fps_);
    
    // Set camera settings
    if (brightness_ != 0) {
        cap_.set(cv::CAP_PROP_BRIGHTNESS, brightness_);
    }
    if (contrast_ != 0) {
        cap_.set(cv::CAP_PROP_CONTRAST, contrast_);
    }
    if (saturation_ != 0) {
        cap_.set(cv::CAP_PROP_SATURATION, saturation_);
    }
    
    is_capturing_ = true;
    last_capture_time_ = std::chrono::steady_clock::now();
    
    RCLCPP_INFO(this->get_logger(), "Camera initialized: %dx%d @ %.1f fps, Quality: %d", 
                image_width_, image_height_, fps_, quality_);
}

void Esp32CamNode::setup_camera_info()
{
    // Setup camera info message
    camera_info_msg_.header.frame_id = frame_id_;
    camera_info_msg_.width = image_width_;
    camera_info_msg_.height = image_height_;
    
    // Set distortion model
    camera_info_msg_.distortion_model = "plumb_bob";
    
    // Set camera matrix (example values - should be calibrated for real camera)
    camera_info_msg_.k[0] = 525.0;  // fx
    camera_info_msg_.k[1] = 0.0;
    camera_info_msg_.k[2] = 320.0;   // cx
    camera_info_msg_.k[3] = 0.0;
    camera_info_msg_.k[4] = 525.0;  // fy
    camera_info_msg_.k[5] = 240.0;   // cy
    camera_info_msg_.k[6] = 0.0;
    camera_info_msg_.k[7] = 0.0;
    camera_info_msg_.k[8] = 1.0;
    
    // Set distortion coefficients (example values)
    camera_info_msg_.d = {0.0, 0.0, 0.0, 0.0, 0.0};
    
    // Set rectification matrix (identity)
    camera_info_msg_.r[0] = 1.0;
    camera_info_msg_.r[1] = 0.0;
    camera_info_msg_.r[2] = 0.0;
    camera_info_msg_.r[3] = 0.0;
    camera_info_msg_.r[4] = 1.0;
    camera_info_msg_.r[5] = 0.0;
    camera_info_msg_.r[6] = 0.0;
    camera_info_msg_.r[7] = 0.0;
    camera_info_msg_.r[8] = 1.0;
    
    // Set projection matrix
    camera_info_msg_.p[0] = 525.0;  // fx
    camera_info_msg_.p[1] = 0.0;
    camera_info_msg_.p[2] = 320.0;   // cx
    camera_info_msg_.p[3] = 0.0;
    camera_info_msg_.p[4] = 0.0;
    camera_info_msg_.p[5] = 525.0;  // fy
    camera_info_msg_.p[6] = 240.0;   // cy
    camera_info_msg_.p[7] = 0.0;
    camera_info_msg_.p[8] = 0.0;
    camera_info_msg_.p[9] = 0.0;
    camera_info_msg_.p[10] = 1.0;
    camera_info_msg_.p[11] = 0.0;
}

void Esp32CamNode::capture_timer_callback()
{
    if (is_capturing_) {
        publish_image();
        publish_camera_info();
    }
}

void Esp32CamNode::status_timer_callback()
{
    publish_status();
}

void Esp32CamNode::publish_image()
{
    if (!is_capturing_ || !is_connected_ || !cap_.isOpened()) {
        return;
    }
    
    cv::Mat frame;
    cap_ >> frame;
    
    if (frame.empty()) {
        RCLCPP_WARN_THROTTLE(this->get_logger(), *this->get_clock(), 1000, 
                            "Empty frame received from ESP32-CAM");
        return;
    }
    
    // Convert to ROS2 image message
    cv_bridge::CvImage cv_image;
    cv_image.header.stamp = this->now();
    cv_image.header.frame_id = frame_id_;
    cv_image.encoding = image_encoding_;
    cv_image.image = frame;
    
    // Publish image
    image_pub_->publish(*cv_image.toImageMsg());
    
    // Update timing
    last_capture_time_ = std::chrono::steady_clock::now();
}

void Esp32CamNode::publish_camera_info()
{
    camera_info_msg_.header.stamp = this->now();
    camera_info_pub_->publish(camera_info_msg_);
}

void Esp32CamNode::publish_status()
{
    auto status_msg = std_msgs::msg::String();
    std::string status_text = "ESP32-CAM: Active, Capturing: " + 
                             std::string(is_capturing_ ? "Yes" : "No") +
                             ", Connected: " + std::string(is_connected_ ? "Yes" : "No") +
                             ", URL: " + camera_url_;
    status_msg.data = status_text;
    status_pub_->publish(status_msg);
}

} // namespace esp32_cam

// Main function for standalone executable
int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<esp32_cam::Esp32CamNode>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}
