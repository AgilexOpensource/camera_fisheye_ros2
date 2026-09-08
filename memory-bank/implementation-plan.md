# 实现计划

## 阶段 1：整理当前能力

- 确认 `scanner.py` 负责扫描 `/dev/video*` 并读取 udev 属性。
- 确认 `models.py` 定义 `CameraInfo`、`CameraConfig`、`CameraMapping`。
- 确认 `yaml_manager.py` 负责 `config/cameras.yaml` 的读取、写入和交互式创建。
- 确认 `resolver.py` 负责别名到当前设备节点的解析和诊断。
- 确认 `CMakeLists.txt` 会安装脚本、launch 和 config 目录。

## 阶段 2：修复接口一致性

- 检查 `CameraResolver` 调用的 `CameraScanner.find_by_usb_path()` 是否存在。
- 如果缺失，在 `CameraScanner` 中补充 `find_by_usb_path(usb_path)`。
- 检查 `yaml_manager.update()` 中 serial/product 匹配逻辑是否正确。
- 统一旧版 `camera_scan.py` 与模块化实现的职责边界。

## 阶段 3：完善命令行工作流

- 明确扫描命令：列出所有 capture 摄像头。
- 明确配置生成命令：交互式写入 `config/cameras.yaml`。
- 明确检查命令：验证配置相机是否可解析。
- 明确诊断命令：输出配置数、发现数、缺失数和设备详情。

## 阶段 4：ROS 2 节点集成

- 以 `read_camera_node.py` 作为当前相机读取入口。
- 节点通过参数 `usb_path` 解析设备路径，不再读取 `cameras.yaml`。
- 通过 `read_camera.launch.py` 的 `configurable_parameters` 暴露节点名、命名空间、usb_path、帧率、分辨率、frame id、话题、FPS 日志和重连参数。
- 文档不得引用当前源码中不存在的旧节点、旧 launch 或旧参数 YAML。

## 阶段 5：验证

- 在有 USB 摄像头的设备上运行扫描。
- 生成 `cameras.yaml` 后重启或重新插拔摄像头。
- 验证别名仍能解析到正确 `/dev/videoX`。
- 使用 `colcon build` 验证安装规则。
- 使用 ROS 2 launch 验证节点能正常启动并发布图像。

## 阶段 6：文档补充

- 补充使用说明。
- 补充常见故障排查。
- 补充配置示例。
- 记录硬件连接约束，例如 USB 口变化会改变 `usb_path`。

## 阶段 7：运行稳定性增强

- 使用完整 `/dev/videoX` 路径和 V4L2 后端打开相机，记录实际协商格式。
- 图像和 camera info 发布器统一使用可靠 QoS。
- 增加可动态开关的发布端 FPS 统计日志。
- 启动时相机离线时保持重试，运行中连续读帧失败后自动释放并重连。
- 重连时通过 alias 对应的稳定 `usb_path` 重新解析当前 `/dev/videoX`。
- 所有关键运行日志包含 `usb_path`，方便现场定位设备和物理端口。

验证要求：

- 语法检查和 `colcon build --packages-select fisheye_ros2` 通过。
- 验证正常采集时打开日志显示实际格式、分辨率和 FPS。
- 验证启动前未插相机、运行中拔出相机、重新插回原 USB 位置三种场景。
- 验证 `enable_fps_log` 开关和 `fps_log_interval` 间隔。
