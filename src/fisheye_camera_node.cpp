#include <algorithm>
#include <cctype>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <regex>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>

#include <opencv2/videoio.hpp>

#include "ament_index_cpp/get_package_share_directory.hpp"
#include "cv_bridge/cv_bridge.h"
#include "geometry_msgs/msg/transform_stamped.hpp"
#include "image_transport/image_transport.hpp"
#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/image_encodings.hpp"
#include "sensor_msgs/msg/camera_info.hpp"
#include "sensor_msgs/msg/image.hpp"
#include "tf2_ros/transform_broadcaster.h"

namespace
{

constexpr char kFisheyeProduct[] = "DECXIN  CAMERA: DECXIN  CAMERA";
constexpr char kFisheyeVendorId[] = "1bcf";
constexpr char kFisheyeProductId[] = "2cd1";

struct CameraDevice
{
  std::string device;
  std::string usb_path;
};

std::string trim(const std::string & value)
{
  const auto begin = std::find_if_not(value.begin(), value.end(), [](unsigned char ch) {
    return std::isspace(ch) != 0;
  });
  const auto end = std::find_if_not(value.rbegin(), value.rend(), [](unsigned char ch) {
    return std::isspace(ch) != 0;
  }).base();
  if (begin >= end) {
    return "";
  }
  return std::string(begin, end);
}

std::string safe_name(const std::string & value)
{
  static const std::regex pattern("[^A-Za-z0-9_]");
  return std::regex_replace(trim(value), pattern, "_");
}

std::string normalize_product(const std::string & product)
{
  std::string normalized;
  bool pending_space = false;
  for (unsigned char ch : product) {
    if (std::isspace(ch) != 0) {
      if (!normalized.empty()) {
        pending_space = true;
      }
      continue;
    }
    if (pending_space) {
      normalized.push_back(' ');
      pending_space = false;
    }
    normalized.push_back(static_cast<char>(ch));
  }
  return normalized;
}

std::string ascii_lower(std::string value)
{
  std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
    return static_cast<char>(std::tolower(ch));
  });
  return value;
}

int video_index(const std::string & device)
{
  static const std::regex pattern("/dev/video(\\d+)");
  std::smatch match;
  if (!std::regex_match(device, match, pattern)) {
    return 1000000000;
  }
  return std::stoi(match[1].str());
}

std::optional<std::string> parse_usb_path(const std::string & path)
{
  static const std::regex pattern("usb-\\d+:([0-9\\-\\.]+:\\d+\\.\\d+)");
  std::smatch match;
  if (!std::regex_search(path, match, pattern)) {
    return std::nullopt;
  }
  return "1-" + match[1].str();
}

bool is_video_device_path(const std::string & device)
{
  static const std::regex pattern("/dev/video\\d+");
  return std::regex_match(device, pattern);
}

std::map<std::string, std::string> read_udev(const std::string & device)
{
  std::map<std::string, std::string> properties;
  if (!is_video_device_path(device)) {
    return properties;
  }

  const std::string command = "udevadm info -q property -n " + device + " 2>/dev/null";
  FILE * pipe = popen(command.c_str(), "r");
  if (pipe == nullptr) {
    return properties;
  }

  char buffer[512];
  std::string output;
  while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
    output += buffer;
  }
  const int status = pclose(pipe);
  if (status != 0) {
    return {};
  }

  std::istringstream lines(output);
  std::string line;
  while (std::getline(lines, line)) {
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }
    const auto split = line.find('=');
    if (split == std::string::npos) {
      continue;
    }
    properties.emplace(line.substr(0, split), line.substr(split + 1));
  }
  return properties;
}

bool is_fisheye_camera(
  const std::string & product,
  const std::string & vendor_id,
  const std::string & product_id)
{
  return normalize_product(product) == normalize_product(kFisheyeProduct) &&
         ascii_lower(vendor_id) == kFisheyeVendorId &&
         ascii_lower(product_id) == kFisheyeProductId;
}

std::optional<CameraDevice> parse_camera(
  const std::string & device,
  const std::map<std::string, std::string> & properties)
{
  const auto capability = properties.find("ID_V4L_CAPABILITIES");
  if (capability == properties.end() || capability->second.find("capture") == std::string::npos) {
    return std::nullopt;
  }

  const auto property = [&properties](const std::string & key) {
    const auto found = properties.find(key);
    return found == properties.end() ? std::string() : found->second;
  };
  const std::string product = property("ID_V4L_PRODUCT").empty() ? "Unknown" : property("ID_V4L_PRODUCT");
  const std::string vendor_id = property("ID_VENDOR_ID");
  const std::string product_id = property("ID_MODEL_ID");
  if (!is_fisheye_camera(product, vendor_id, product_id)) {
    return std::nullopt;
  }

  const auto usb_path = parse_usb_path(property("ID_PATH"));
  if (!usb_path.has_value()) {
    return std::nullopt;
  }
  return CameraDevice{device, *usb_path};
}

std::vector<CameraDevice> scan_cameras()
{
  std::vector<std::string> devices;
  std::error_code error;
  for (const auto & entry : std::filesystem::directory_iterator("/dev", error)) {
    const std::string path = entry.path().string();
    if (is_video_device_path(path)) {
      devices.push_back(path);
    }
  }
  std::sort(devices.begin(), devices.end());

  std::vector<CameraDevice> cameras;
  for (const auto & device : devices) {
    auto camera = parse_camera(device, read_udev(device));
    if (camera.has_value()) {
      cameras.push_back(std::move(*camera));
    }
  }
  return cameras;
}

std::string installed_package_version()
{
  try {
    const auto share = ament_index_cpp::get_package_share_directory("fisheye_ros2");
    std::ifstream input(share + "/package.xml");
    static const std::regex pattern("<version>\\s*([^<]+?)\\s*</version>");
    std::string line;
    std::smatch match;
    while (std::getline(input, line)) {
      if (std::regex_search(line, match, pattern)) {
        return match[1].str();
      }
    }
  } catch (const std::exception &) {
  }
  return "unknown";
}

std::vector<std::string> split_plugins(const std::string & text)
{
  std::vector<std::string> plugins;
  std::string current;
  for (char ch : text) {
    if (ch == ',' || ch == ';') {
      const std::string item = trim(current);
      if (!item.empty()) {
        plugins.push_back(item);
      }
      current.clear();
    } else {
      current.push_back(ch);
    }
  }
  const std::string item = trim(current);
  if (!item.empty()) {
    plugins.push_back(item);
  }
  return plugins;
}

std::string join_plugins(const std::vector<std::string> & plugins)
{
  std::ostringstream joined;
  for (size_t index = 0; index < plugins.size(); ++index) {
    if (index != 0) {
      joined << ", ";
    }
    joined << plugins[index];
  }
  return joined.str();
}

std::string one_decimal(double value)
{
  std::ostringstream formatted;
  formatted.setf(std::ios::fixed);
  formatted.precision(1);
  formatted << value;
  return formatted.str();
}

std::string transport_parameter_name(
  const rclcpp::Node & node,
  const std::string & base_topic)
{
  const std::string image_topic = rclcpp::expand_topic_or_service_name(
    base_topic, node.get_name(), node.get_namespace());
  const auto namespace_length = node.get_effective_namespace().length();
  std::string name = image_topic.size() > namespace_length ?
    image_topic.substr(namespace_length) : image_topic;
  std::replace(name.begin(), name.end(), '/', '.');
  if (!name.empty() && name.front() == '.') {
    name.erase(name.begin());
  }
  return name + ".enable_pub_plugins";
}

}  // namespace

class ReadCameraNode : public rclcpp::Node
{
public:
  ReadCameraNode()
  : Node("fisheye_camera_node")
  {
    declare_parameter("usb_path", "");
    declare_parameter("camera_name", "camera_fisheye");
    declare_parameter("camera_fps", 30);
    declare_parameter("camera_height", 480);
    declare_parameter("camera_width", 640);
    declare_parameter("camera_frame_id", "");
    declare_parameter("image_topic", "");
    declare_parameter("camera_info_topic", "");
    declare_parameter("enable_fps_log", false);
    declare_parameter("fps_log_interval", 1.0);
    declare_parameter("reconnect_interval", 2.0);
    declare_parameter("use_image_transport", false);
    declare_parameter(
      "image_transport_plugins",
      "image_transport/raw,image_transport/vaapi_compress");

    usb_path_ = trim(get_parameter("usb_path").as_string());
    camera_name_ = safe_name(get_parameter("camera_name").as_string());
    if (camera_name_.empty()) {
      camera_name_ = "camera_fisheye";
    }
    camera_fps_ = static_cast<int>(get_parameter("camera_fps").as_int());
    camera_height_ = static_cast<int>(get_parameter("camera_height").as_int());
    camera_width_ = static_cast<int>(get_parameter("camera_width").as_int());

    std::string frame_id = trim(get_parameter("camera_frame_id").as_string());
    while (!frame_id.empty() && frame_id.front() == '/') {
      frame_id.erase(frame_id.begin());
    }
    camera_frame_id_ = frame_id.empty() ? camera_name_ : frame_id;

    const std::string image_topic = trim(get_parameter("image_topic").as_string());
    const std::string info_topic = trim(get_parameter("camera_info_topic").as_string());
    image_topic_ = image_topic.empty() ?
      "/" + camera_frame_id_ + "/color/image_raw" : image_topic;
    camera_info_topic_ = info_topic.empty() ?
      "/" + camera_frame_id_ + "/color/camera_info" : info_topic;
    use_image_transport_ = get_parameter("use_image_transport").as_bool();
    usb_path_pinned_ = !usb_path_.empty();

    const auto qos = rclcpp::QoS(rclcpp::KeepLast(10)).reliable().durability_volatile();
    if (use_image_transport_) {
      const auto plugins = split_plugins(get_parameter("image_transport_plugins").as_string());
      const std::vector<std::string> selected = plugins.empty() ?
        std::vector<std::string>{
          "image_transport/raw",
          "image_transport/vaapi_compress"} : plugins;
      const std::string plugin_parameter = transport_parameter_name(*this, image_topic_);
      const auto enabled_plugins = declare_parameter(plugin_parameter, selected);

      rmw_qos_profile_t transport_qos = rmw_qos_profile_default;
      transport_qos.history = RMW_QOS_POLICY_HISTORY_KEEP_LAST;
      transport_qos.depth = 10;
      transport_qos.reliability = RMW_QOS_POLICY_RELIABILITY_RELIABLE;
      transport_qos.durability = RMW_QOS_POLICY_DURABILITY_VOLATILE;
      transport_pub_ = image_transport::create_publisher(this, image_topic_, transport_qos);
      RCLCPP_INFO(
        get_logger(), "image publisher=image_transport plugins=[%s]",
        join_plugins(enabled_plugins).c_str());
    } else {
      image_pub_ = create_publisher<sensor_msgs::msg::Image>(image_topic_, qos);
      RCLCPP_INFO(get_logger(), "image publisher=sensor_msgs/Image");
    }

    info_pub_ = create_publisher<sensor_msgs::msg::CameraInfo>(camera_info_topic_, qos);
    tf_broadcaster_ = std::make_unique<tf2_ros::TransformBroadcaster>(*this);
    RCLCPP_INFO(get_logger(), "fisheye_ros2 v%s", installed_package_version().c_str());
  }

  ~ReadCameraNode() override
  {
    cleanup();
  }

  bool start()
  {
    if (!usb_path_.empty()) {
      if (!acquire_device_lock()) {
        return false;
      }
    } else {
      RCLCPP_INFO(
        get_logger(), "usb_path is empty; auto-selecting a DECXIN fisheye camera");
    }

    timer_ = create_wall_timer(
      std::chrono::milliseconds(1),
      [this]() {publish_frame();});
    try_reconnect(true);
    return !lock_conflict_;
  }

  void cleanup()
  {
    if (capture_.isOpened()) {
      capture_.release();
    }
    if (lock_fd_ >= 0) {
      flock(lock_fd_, LOCK_UN);
      close(lock_fd_);
      lock_fd_ = -1;
    }
  }

private:
  bool acquire_device_lock()
  {
    std::string safe_path = safe_name(usb_path_);
    if (safe_path.empty()) {
      safe_path = "unknown";
    }
    const std::string path = "/tmp/fisheye_ros2_" + safe_path + ".lock";
    lock_fd_ = open(path.c_str(), O_CREAT | O_RDWR, 0644);
    if (lock_fd_ < 0) {
      RCLCPP_ERROR(
        get_logger(), "failed to open lock file %s for usb_path=%s",
        path.c_str(), usb_path_.c_str());
      return false;
    }

    if (flock(lock_fd_, LOCK_EX | LOCK_NB) != 0) {
      RCLCPP_ERROR(
        get_logger(), "usb_path=%s is already in use by another node",
        usb_path_.c_str());
      close(lock_fd_);
      lock_fd_ = -1;
      return false;
    }

    const std::string pid = std::to_string(getpid());
    if (ftruncate(lock_fd_, 0) == 0) {
      const ssize_t written = write(lock_fd_, pid.data(), pid.size());
      (void)written;
    }
    return true;
  }

  std::optional<CameraDevice> resolve_camera()
  {
    const auto cameras = scan_cameras();
    if (!usb_path_.empty()) {
      for (const auto & camera : cameras) {
        if (camera.usb_path == usb_path_) {
          return camera;
        }
      }
      return std::nullopt;
    }
    if (cameras.empty()) {
      return std::nullopt;
    }

    const auto selected = std::min_element(
      cameras.begin(), cameras.end(),
      [](const CameraDevice & lhs, const CameraDevice & rhs) {
        return video_index(lhs.device) < video_index(rhs.device);
      });
    if (cameras.size() == 1) {
      RCLCPP_INFO(
        get_logger(), "auto-selected the only camera usb_path=%s device=%s",
        selected->usb_path.c_str(), selected->device.c_str());
    } else {
      RCLCPP_INFO(
        get_logger(),
        "auto-selected smallest video device among %zu cameras usb_path=%s device=%s",
        cameras.size(), selected->usb_path.c_str(), selected->device.c_str());
    }
    return *selected;
  }

  bool open_camera(const std::string & video_device)
  {
    if (capture_.isOpened()) {
      capture_.release();
    }

    capture_.open(video_device, cv::CAP_V4L2);
    if (!capture_.isOpened()) {
      capture_.release();
      RCLCPP_WARN(
        get_logger(), "failed to open device=%s usb_path=%s",
        video_device.c_str(), usb_path_.c_str());
      return false;
    }

    capture_.set(cv::CAP_PROP_FOURCC, cv::VideoWriter::fourcc('M', 'J', 'P', 'G'));
    capture_.set(cv::CAP_PROP_FRAME_WIDTH, camera_width_);
    capture_.set(cv::CAP_PROP_FRAME_HEIGHT, camera_height_);
    capture_.set(cv::CAP_PROP_FPS, camera_fps_);

    const int fourcc_value = static_cast<int>(capture_.get(cv::CAP_PROP_FOURCC));
    std::string fourcc(4, '\0');
    for (int index = 0; index < 4; ++index) {
      fourcc[static_cast<size_t>(index)] = static_cast<char>((fourcc_value >> (8 * index)) & 0xFF);
    }
    const int actual_width = static_cast<int>(capture_.get(cv::CAP_PROP_FRAME_WIDTH));
    const int actual_height = static_cast<int>(capture_.get(cv::CAP_PROP_FRAME_HEIGHT));
    const double actual_fps = capture_.get(cv::CAP_PROP_FPS);
    RCLCPP_INFO(
      get_logger(),
      "camera_name='%s' usb_path=%s device=%s opened: %dx%d %s @ %s FPS",
      camera_name_.c_str(), usb_path_.c_str(), video_device.c_str(),
      actual_width, actual_height, fourcc.c_str(), one_decimal(actual_fps).c_str());
    video_device_ = video_device;
    read_failure_count_ = 0;
    return true;
  }

  bool try_reconnect(bool force)
  {
    const auto now = std::chrono::steady_clock::now();
    const double interval = std::max(get_parameter("reconnect_interval").as_double(), 0.1);
    if (!force &&
      std::chrono::duration<double>(now - last_reconnect_attempt_).count() < interval)
    {
      return false;
    }

    last_reconnect_attempt_ = now;
    const std::string usb_path_log = usb_path_.empty() ? "auto" : usb_path_;
    RCLCPP_INFO(
      get_logger(), "reconnect attempt camera_name='%s' usb_path=%s",
      camera_name_.c_str(), usb_path_log.c_str());

    const auto camera = resolve_camera();
    if (!camera.has_value()) {
      RCLCPP_WARN(
        get_logger(),
        "camera not found camera_name='%s' usb_path=%s; retry in %ss",
        camera_name_.c_str(), usb_path_log.c_str(), one_decimal(interval).c_str());
      return false;
    }

    if (!usb_path_pinned_) {
      usb_path_ = camera->usb_path;
      if (!acquire_device_lock()) {
        lock_conflict_ = true;
        return false;
      }
      usb_path_pinned_ = true;
    }
    return open_camera(camera->device);
  }

  void publish_frame()
  {
    if (lock_conflict_) {
      if (rclcpp::ok()) {
        rclcpp::shutdown();
      }
      return;
    }

    if (!capture_.isOpened()) {
      try_reconnect(false);
      return;
    }

    cv::Mat frame;
    const bool ok = capture_.read(frame);
    if (!ok || frame.empty()) {
      ++read_failure_count_;
      if (read_failure_count_ >= 3) {
        RCLCPP_WARN(
          get_logger(), "camera read failed; reconnecting device=%s usb_path=%s",
          video_device_.c_str(), usb_path_.c_str());
        capture_.release();
        last_reconnect_attempt_ = std::chrono::steady_clock::time_point();
      }
      return;
    }
    read_failure_count_ = 0;

    const auto stamp = now();
    const std::string color_frame = camera_frame_id_ + "_color";
    std_msgs::msg::Header header;
    header.stamp = stamp;
    header.frame_id = color_frame;

    cv_bridge::CvImage cv_image(header, sensor_msgs::image_encodings::BGR8, frame);
    const auto image = cv_image.toImageMsg();
    if (use_image_transport_) {
      transport_pub_.publish(image);
    } else {
      image_pub_->publish(*image);
    }
    update_fps_log();

    sensor_msgs::msg::CameraInfo info;
    info.header.stamp = stamp;
    info.header.frame_id = color_frame;
    info_pub_->publish(info);

    geometry_msgs::msg::TransformStamped transform;
    transform.header.stamp = stamp;
    transform.header.frame_id = camera_frame_id_;
    transform.child_frame_id = color_frame;
    transform.transform.rotation.w = 1.0;
    tf_broadcaster_->sendTransform(transform);
  }

  void update_fps_log()
  {
    const bool enabled = get_parameter("enable_fps_log").as_bool();
    const auto now = std::chrono::steady_clock::now();
    if (!enabled) {
      fps_logging_active_ = false;
      return;
    }
    if (!fps_logging_active_) {
      fps_logging_active_ = true;
      fps_frame_count_ = 0;
      fps_window_start_ = now;
      return;
    }

    ++fps_frame_count_;
    const double interval = std::max(get_parameter("fps_log_interval").as_double(), 0.1);
    const double elapsed = std::chrono::duration<double>(now - fps_window_start_).count();
    if (elapsed >= interval) {
      const double fps = static_cast<double>(fps_frame_count_) / elapsed;
      std::ostringstream formatted;
      formatted.setf(std::ios::fixed);
      formatted.precision(2);
      formatted << fps;
      RCLCPP_INFO(
        get_logger(), "publish_fps=%s usb_path=%s device=%s",
        formatted.str().c_str(), usb_path_.c_str(), video_device_.c_str());
      fps_frame_count_ = 0;
      fps_window_start_ = now;
    }
  }

  std::string usb_path_;
  std::string camera_name_;
  std::string camera_frame_id_;
  std::string image_topic_;
  std::string camera_info_topic_;
  std::string video_device_;
  int camera_fps_{30};
  int camera_height_{480};
  int camera_width_{640};
  bool use_image_transport_{false};
  bool usb_path_pinned_{false};
  bool lock_conflict_{false};
  bool fps_logging_active_{false};
  int lock_fd_{-1};
  int read_failure_count_{0};
  int fps_frame_count_{0};
  std::chrono::steady_clock::time_point last_reconnect_attempt_{};
  std::chrono::steady_clock::time_point fps_window_start_{};

  cv::VideoCapture capture_;
  rclcpp::Publisher<sensor_msgs::msg::Image>::SharedPtr image_pub_;
  image_transport::Publisher transport_pub_;
  rclcpp::Publisher<sensor_msgs::msg::CameraInfo>::SharedPtr info_pub_;
  std::unique_ptr<tf2_ros::TransformBroadcaster> tf_broadcaster_;
  rclcpp::TimerBase::SharedPtr timer_;
};

void request_shutdown(int)
{
  if (rclcpp::ok()) {
    rclcpp::shutdown();
  }
}

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  std::signal(SIGINT, request_shutdown);
  std::signal(SIGTERM, request_shutdown);

  std::shared_ptr<ReadCameraNode> node;
  try {
    node = std::make_shared<ReadCameraNode>();
  } catch (const std::exception & ex) {
    RCLCPP_FATAL(rclcpp::get_logger("fisheye_camera_node"), "%s", ex.what());
    rclcpp::shutdown();
    return 1;
  }

  if (!node->start()) {
    node->cleanup();
    node.reset();
    rclcpp::shutdown();
    return 1;
  }

  rclcpp::spin(node);
  node->cleanup();
  node.reset();
  if (rclcpp::ok()) {
    rclcpp::shutdown();
  }
  return 0;
}
