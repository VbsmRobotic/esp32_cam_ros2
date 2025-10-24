# ESP32-CAM ROS2 Driver

A complete ROS2 driver package for the ESP32-CAM camera module with real-time streaming and image processing capabilities.

## Features

- **Real-time Streaming**: Direct connection to ESP32-CAM HTTP stream
- **High Performance**: Configurable resolution and FPS
- **Image Processing**: OpenCV integration for real-time processing
- **ROS2 Integration**: Standard sensor_msgs/Image and CameraInfo
- **Configurable Parameters**: 25+ documented settings via YAML
- **Visualization Ready**: RViz2 and rqt_image_view support

## Hardware Specifications

| Specification | Value |
|---------------|-------|
| **Model** | ESP32-CAM |
| **Camera Sensor** | OV2640 |
| **Resolution** | Up to 2MP (1600x1200) |
| **Stream Format** | MJPEG over HTTP |
| **WiFi** | 802.11 b/g/n |
| **Interface** | HTTP Stream |
| **Flash LED** | Built-in |
| **GPIO** | Configurable pins |

## Installation

```bash
# Clone the repository
git clone https://github.com/VbsmRobotic/esp32_cam_ros2.git
cd esp32_cam_ros2

# Build the package
colcon build
source install/setup.bash
```

## Usage

### Launch the ESP32-CAM Node

```bash
# Source your workspace
source install/setup.bash

# Launch the ESP32-CAM node
ros2 launch esp32_cam esp32_cam.launch.xml
```

### Launch with RViz2 Visualization

```bash
# Launch ESP32-CAM
ros2 launch esp32_cam esp32_cam.launch.xml

# In another terminal, launch RViz2
rviz2 -d install/esp32_cam/share/esp32_cam/rviz/esp32_cam.rviz
```

### View with rqt_image_view

```bash
# Launch ESP32-CAM
ros2 launch esp32_cam esp32_cam.launch.xml

# In another terminal, launch rqt_image_view
rqt_image_view
```

## Topics

| Topic | Type | Description |
|-------|------|-------------|
| `/image_raw` | `sensor_msgs/msg/Image` | Raw camera image data |
| `/camera_info` | `sensor_msgs/msg/CameraInfo` | Camera calibration information |
| `/esp32_cam/status` | `std_msgs/msg/String` | Node status information |

## Frame ID

The default frame ID for published `Image` messages is `camera`.

## Configuration

All parameters are configured in `config/esp32_cam_params.yaml`:

- **Camera URL**: `http://192.168.1.100:81/stream` (change IP to your ESP32-CAM)
- **Resolution**: 640x480 (configurable)
- **FPS**: 30.0 Hz (adjustable)
- **Quality**: 10 (JPEG compression, 1-63)
- **Image Encoding**: bgr8 (OpenCV compatible)

## ESP32-CAM Setup

### 1. Flash ESP32-CAM with CameraWebServer

```cpp
// Example ESP32-CAM code for streaming
#include "esp_camera.h"
#include <WiFi.h>

const char* ssid = "ESP32-CAM";
const char* password = "12345678";

void setup() {
  // Initialize camera
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = 5;
  config.pin_d1 = 18;
  config.pin_d2 = 19;
  config.pin_d3 = 21;
  config.pin_d4 = 36;
  config.pin_d5 = 39;
  config.pin_d6 = 34;
  config.pin_d7 = 35;
  config.pin_xclk = 0;
  config.pin_pclk = 22;
  config.pin_vsync = 25;
  config.pin_href = 23;
  config.pin_sscb_sda = 26;
  config.pin_sscb_scl = 27;
  config.pin_pwdn = 32;
  config.pin_reset = -1;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size = FRAMESIZE_VGA;
  config.jpeg_quality = 10;
  config.fb_count = 1;
  
  esp_camera_init(&config);
  
  // Setup WiFi
  WiFi.softAP(ssid, password);
  
  // Start HTTP server
  startCameraServer();
}
```

### 2. Connect to ESP32-CAM WiFi

- SSID: `ESP32-CAM`
- Password: `12345678`
- Access: `http://192.168.4.1`

### 3. Configure Stream URL

Update `camera_url` in `esp32_cam_params.yaml`:
```yaml
camera_url: "http://192.168.4.1:81/stream"
```

## Requirements

- ROS2 Humble/Iron
- OpenCV 4.x
- ESP32-CAM hardware
- WiFi connection
- cv_bridge package

## Dependencies

```bash
# Install required packages
sudo apt install ros-humble-cv-bridge ros-humble-image-transport
sudo apt install ros-humble-rqt-image-view
```

## Author

**VbsmRobotic**  
GitHub: https://github.com/VbsmRobotic/esp32_cam_ros2
