# 技术选型

## 运行平台

- Ubuntu/Linux。
- ROS 2。
- DECXIN USB V4L2 鱼眼相机设备。

## ROS 2 包类型

- 包名：`fisheye_ros2`。
- 构建系统：`ament_cmake`。
- 主要实现语言：Python 3。
- 安装方式：通过 `CMakeLists.txt` 显式安装 `camera_scan.py`、`camera_info_tools.py`、`models.py`、`read_camera_node.py`、`resolver.py`、`scanner.py`、`utils.py`、`yaml_manager.py`、`launch` 和 `config`。

## 主要依赖

- `rclpy`：ROS 2 Python 节点支持。
- `sensor_msgs`：图像消息类型。
- `cv_bridge`：OpenCV 与 ROS 图像消息转换。
- OpenCV V4L2 后端：按设备路径采集图像并请求 MJPG、分辨率和帧率。
- `tf2_ros`：TF 支持。
- `geometry_msgs`：几何消息类型。
- `ament_index_python`：ROS 2 包资源路径查询。
- `launch` / `launch_ros`：启动文件支持。
- `PyYAML`：读取和写入 `cameras.yaml`。
- Linux `udevadm`：读取设备 udev 属性。

## 关键数据来源

- `/dev/video*`：系统视频设备节点。
- `udevadm info -q property -n <device>`：设备属性。
- `ID_V4L_CAPABILITIES`：判断是否支持 capture。
- `ID_V4L_PRODUCT`：必须匹配 `DECXIN  CAMERA: DECXIN  CAMERA`。
- `ID_VENDOR_ID` / `ID_MODEL_ID`：必须匹配 `1bcf:2cd1`。
- `ID_PATH`：推导稳定 USB 物理路径。
- `ID_V4L_PRODUCT`、`ID_VENDOR`、`ID_VENDOR_ID`、`ID_MODEL_ID`、`ID_SERIAL_SHORT`：用于展示、诊断和辅助匹配。

## 配置文件

- 路径：`config/cameras.yaml`。
- 当前结构：

```yaml
cameras:
  fisheye:
    usb_path: 1-10.1:1.0
    product: 'DECXIN  CAMERA: DECXIN  CAMERA'
    vendor: DECXIN_CAMERA
    vendor_id: 1bcf
    product_id: 2cd1
    serial: 01.00.00
```

## 设计原则

- 以 `usb_path` 作为稳定绑定依据。
- 以 `Product=DECXIN  CAMERA: DECXIN  CAMERA` 和 `VID:PID=1bcf:2cd1` 作为鱼眼设备过滤依据。
- 将扫描、配置读写、解析逻辑拆分为独立模块。
- 保持 ROS 2 包结构简单，便于 colcon 构建和部署。
- 命令行工具优先满足部署和诊断需求。
- 图像和 camera info 使用 `RELIABLE`、`VOLATILE`、深度 10 的 QoS，以匹配当前本机大图像传输需求。
- 通过单调时钟统计发布端 FPS，通过稳定 `usb_path` 重解析设备实现自动重连。
