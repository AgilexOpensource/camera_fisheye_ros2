# 架构说明

## 总体架构

`fisheye-ros2` 当前采用轻量模块化结构，将 DECXIN 鱼眼相机发现、配置持久化、别名解析和 ROS 2 节点运行分开处理。

```text
/dev/video* + udevadm
        |
        v
CameraScanner
  filter: DECXIN  CAMERA / 1bcf:2cd1
        |
        +------------------+
        |                  |
        v                  v
CameraYamlManager      usb_path ROS param
(CLI / 诊断)                |
        |                   v
config/cameras.yaml    /dev/videoX + reconnect
                           |
                           v
                 Image / CameraInfo / TF
```

## 模块职责

## `scripts/models.py`

定义核心数据结构：

- `CameraInfo`：系统当前检测到的物理相机信息。
- `CameraConfig`：YAML 中保存的相机配置。
- `CameraMapping`：别名到当前设备路径的解析结果。

## `scripts/scanner.py`

负责发现摄像头：

- 遍历 `/dev/video*`。
- 调用 `udevadm` 读取设备属性。
- 过滤非 capture 设备。
- 过滤非 DECXIN 鱼眼设备，只保留 `Product=DECXIN  CAMERA: DECXIN  CAMERA` 且 `VID:PID=1bcf:2cd1` 的设备。
- 从 `ID_PATH` 中解析稳定的 `usb_path`。
- 返回 `CameraInfo` 列表。

## `scripts/yaml_manager.py`

负责配置管理：

- 默认读取 `config/cameras.yaml`。
- 将 YAML 内容转换为 `CameraConfig`。
- 支持保存配置。
- 支持交互式创建配置。
- 支持根据扫描结果更新配置。

## `scripts/resolver.py`

负责别名解析：

- 读取 YAML 配置。
- 使用 `usb_path` 在当前扫描结果中查找设备。
- 返回 alias 对应的 `/dev/videoX`。
- 提供 `check()` 和 `doctor()` 诊断输出。

## `scripts/read_camera_node.py`

负责按 ROS 参数启动读取节点：

- 必填参数已改为可选：`usb_path` 为空时自动选择一台当前 DECXIN 鱼眼。
- 通过 `CameraScanner.find_by_usb_path()` 或 `select_default()` 扫描当前可 capture 的 DECXIN 鱼眼相机，解析实际 `/dev/videoX`。
- 自动选择规则：只有一台时打开它；多台时选择 `/dev/videoN` 编号更小的设备，并钉住该 `usb_path` 用于后续重连。
- 使用 OpenCV 打开相机并发布图像、camera info 和 TF。
- 使用 V4L2 后端按完整 `/dev/videoX` 路径打开设备，并请求 MJPG、配置分辨率和帧率。
- 图像和 camera info 使用 `RELIABLE`、`VOLATILE`、深度 10 的 QoS。
- 启动时设备未出现会保持节点运行，并按 `reconnect_interval` 重新按 `usb_path` 扫描。
- 连续 3 次读帧失败后释放设备并进入重连，设备恢复后继续发布。
- 可通过 `enable_fps_log` 和 `fps_log_interval` 输出发布端实际 FPS。
- 打开、失败、重连和 FPS 日志携带 `usb_path`，便于定位物理连接。
- 使用 `usb_path` 锁防止同一设备被多个节点重复打开；后启动节点会退出。

## `launch/read_camera.launch.py`

通过 `configurable_parameters` 启动 `read_camera_node.py`，参数包括：

- `camera_name`、`camera_namespace`
- `usb_path`
- `camera_fps`、`camera_height`、`camera_width`
- `camera_frame_id`、`image_topic`、`camera_info_topic`
- `enable_fps_log`、`fps_log_interval`、`reconnect_interval`
- `log_level`、`output`

节点参数使用 `ParameterValue` 传入类型化 ROS 参数。该 launch 文件不读取 `cameras.yaml`。后续 manager 可以通过 Include 该文件并展开 YAML 中的 parameters。

## `scripts/camera_scan.py`

当前正式扫描和配置命令入口：

- 扫描 DECXIN 鱼眼相机。
- 打印包含 alias 的扫描表格。
- 支持 `list`、`init`、`update`、`check`、`resolve`、`doctor` 子命令。
- 可交互生成或维护 `cameras.yaml`。

## `config/cameras.yaml`

保存用户定义的相机别名与稳定 USB 路径：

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

## ROS 2 集成

- `package.xml` 声明 ROS 2 运行依赖。
- `CMakeLists.txt` 显式安装脚本、launch 和 config。
- `read_camera_node.py` 通过参数 `usb_path` 解析实际 `/dev/videoX` 后再打开设备；`usb_path` 为空时自动选择一台当前鱼眼。
- 节点不会因相机暂时离线而退出，而是按间隔重试；指定 `usb_path` 时的设备锁冲突仍会启动失败。
- 当前源码入口以 `read_camera_node.py` 和 `read_camera.launch.py` 为准。

## 关键约束

- `usb_path` 与物理 USB 连接位置相关，换 USB 口会改变绑定路径。
- 本工程专用于 DECXIN 鱼眼设备，非 `DECXIN  CAMERA: DECXIN  CAMERA` / `1bcf:2cd1` 设备会被扫描器过滤。
- 多个完全相同且无序列号的 DECXIN 鱼眼相机，仅靠 product 无法可靠区分，应固定 USB 口并使用 `usb_path`。
- 解析依赖 Linux `udevadm`，不适用于非 Linux 平台。
