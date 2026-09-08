# 进度记录

## 2026-07-21

- 创建 `memory-bank` 文档目录。
- 新增设计文档、技术选型、实现计划、进度记录和架构说明。
- 将 `game-design-document.md` 重命名为 `design-document.md`。
- 新增 `history.md`，用于记录用户提示词摘要、AI 回答摘要、文件变更、发现事项和后续约定。
- 完成 `camera_scan.py` 的脚本入口修复，可直接 Python 运行并通过 ROS 2 `ros2 run` 运行。
- 完成可 capture 摄像头扫描输出，显示 `Video`、`USB Path`、`Product`、`VID:PID`、`Serial`。
- 补齐 `CameraScanner.find_by_usb_path()`，恢复 `resolver.py` 所需接口。
- 修正 `yaml_manager.py` 中 serial 更新匹配字段。
- 新增 `README.md`，说明 fisheye_ros2 的环境、构建、扫描、配置、启动、参数、话题和常见问题。
- 新增 `readme-guidelines.md`，记录 README 写作规范和更新约定。
- 扩展 README 中 `camera_scan.py` 子命令详细说明，补充每个命令的用途、使用原因、组合场景和注意事项。
- 新增 `scripts/camera_info_tools.py`，提供按 `usb_path` 和按 `/dev/video*` 查询相机信息的两个工具类。
- `camera_scan.py list` 已增加 `Alias` 列，无 alias 时显示 `none`。
- `camera_scan.py export` 已移除。
- `camera_scan.py init` 已支持已有 YAML 时选择新增未配置相机或覆盖重建配置。
- 已将模块化扫描入口由 `camera_scan1.py` 正式重命名为 `camera_scan.py`。
- 已清理安装目录中历史残留的 `camera_scan1.py`，旧 ROS 入口不再可用。
- 新增 `read_camera_node.py`，通过 `camera_alias` 自动解析 `cameras.yaml` 中的 `usb_path` 并打开当前可 capture 的 `/dev/videoX`。
- 新增 `read_camera.launch.py`，支持通过 launch 参数启动 `read_camera_node.py`。
- 同 alias 重复启动策略已实现为后启动节点退出，不顶替前者。
- `CameraYamlManager` 默认配置路径已修正：源码模式读源码 `config/`，安装模式读 ROS share `config/`。
- `CMakeLists.txt` 已改为显式安装 Python 脚本，避免新增脚本漏装。
- `read_camera_node.py` 信号处理已修复，避免重复 shutdown 异常。
- `fisheye-ros2` 已改为 DECXIN 鱼眼设备专用，扫描器只保留 `DECXIN  CAMERA: DECXIN  CAMERA` / `1bcf:2cd1`。
- 已恢复源码 `config/cameras.yaml`，默认只包含 `fisheye` alias 的 DECXIN 鱼眼配置。
- 已初步梳理 `fisheye-ros2` 当前包结构：
  - `scripts/scanner.py`：摄像头扫描。
  - `scripts/resolver.py`：别名解析与诊断。
  - `scripts/yaml_manager.py`：YAML 配置管理。
  - `scripts/models.py`：数据模型。
  - `config/cameras.yaml`：相机别名配置。
  - `CMakeLists.txt`：ROS 2 安装规则。

## 已发现事项

- `resolver.py` 中调用的 `CameraScanner.find_by_usb_path()` 已补齐。
- `yaml_manager.py` 的 `update()` 逻辑中 `cam.serial == cfg.product` 已修正为 `cam.serial == cfg.serial`。
- `camera_scan.py` 已统一为模块化扫描入口。

## 当前状态

- 文档初始化完成。
- 历史记录机制已建立。
- 功能代码已修改：`camera_scan.py`、`scanner.py`、`resolver.py`、`yaml_manager.py`。
- 已验证：`python3 src/fisheye-ros2/scripts/camera_scan.py list`。
- 已验证：`colcon build --packages-select fisheye_ros2`。
- 已验证：`ros2 run fisheye_ros2 camera_scan.py list`。
- README 文档已初始化。
- README 规范已写入 `memory-bank/readme-guidelines.md`。
- README 已补充 `list`、`init`、`update`、`check`、`resolve`、`doctor` 的详细使用说明。
- 新工具类已验证：`UsbPathCameraInfo("1-9.1:1.0")` 可查询 `/dev/video8`、产品名、`VID:PID` 和序列号。
- 新工具类已验证：`VideoCameraInfo("/dev/video8")` 可查询 `usb_path`、产品名、`VID:PID` 和序列号。
- 已验证：`python3 src/fisheye-ros2/scripts/camera_scan.py list` 显示 Alias 列。
- 已验证：`python3 src/fisheye-ros2/scripts/camera_scan.py --help` 中已无 `export`。
- 已验证：`ros2 run fisheye_ros2 camera_scan.py list` 安装态显示 Alias 列。
- 已验证：`ros2 run fisheye_ros2 camera_scan.py --help` 安装态可用。
- 已验证：`ros2 run fisheye_ros2 camera_scan1.py list` 返回 `No executable found`。
- 已验证：`ros2 run fisheye_ros2 read_camera_node.py --ros-args -p camera_alias:=__missing_alias__` 可执行并在 alias 不存在时报错退出。
- 已验证：`ros2 launch fisheye_ros2 read_camera.launch.py camera_alias:=__missing_alias__` 可启动并在 alias 不存在时报错退出。
- 已验证：`timeout 5s ... ros2 run fisheye_ros2 read_camera_node.py --ros-args -p camera_alias:=fisheye` 能解析并打开 `/dev/video8`。
- 已验证：`camera_scan.py list` 过滤后只显示 `/dev/video8` DECXIN 鱼眼设备。
- 已验证：`camera_scan.py resolve fisheye` 返回 `/dev/video8`。

## 2026-07-22

- 已修正 README 与 memory 文档中的当前源码不一致问题。
- README 不再引用当前源码中不存在的 `camera_fisheye.launch.py`、`fisheye_camera_node` 和 `config/camera_params.yaml`。
- 当前文档入口统一为 `read_camera_node.py`、`read_camera.launch.py`、`camera_scan.py` 和 `config/cameras.yaml`。
- `memory-bank/readme-guidelines.md` 已补充约定：不存在的旧节点、旧 launch 或旧参数 YAML 不得再写入 README。
- `memory-bank/architecture.md`、`tech-stack.md`、`implementation-plan.md` 已按当前实际安装入口更新。
- 已新增 `memory-bank/document-guidelines.md`，记录对外文档和内部协作记录的边界。
- 已更新 `memory-bank/readme-guidelines.md`，明确 README 不得出现 `memory-bank`、AI 提示、AI 回答、AI 历史或内部协作记录。
- 已清理 README 中的内部协作文档引用，包结构不再列出 `memory-bank`。
- 已新增包级 `.gitignore`，忽略 Python 缓存、测试缓存、ROS/colcon 构建产物、CMake 产物、本地编辑器文件和运行日志。
- 已修正 README “相机配置”章节，使 `config/cameras.yaml` 示例与当前源码配置一致：`usb_path: 1-8.1:1.0`，并补充 `vendor`、`vendor_id`、`product_id`、`serial` 字段说明。
- 已修正 README 扫描输出示例、`memory-bank/tech-stack.md` 和 `memory-bank/architecture.md` 中的 `cameras.yaml` 示例。
- 已修正 `camera_scan.py --help` 中的鱼眼包命令说明，使其不再描述为通用 USB 相机扫描。
- README 规范和文档规范中的代码优先条款已改为通用规则，不绑定具体脚本、类名或配置文件名，便于迁移到其它工程复用。
- 已新增 `memory-bank/README.md`，说明内部资料目录用途、每个文件存储内容和维护规则。
- 已按“功能包可作为独立工程打开”的假设扩展包级 `.gitignore`，增加 VS Code、JetBrains、虚拟环境、环境变量、本地缓存、CMake 辅助文件、rosbag 和临时文件忽略规则。

## 2026-07-29

- 已按 `/home/agilex/develop/pyAgxArm/README.md` 的风格，将对外 `README.md` 调整为英文在上、中文在下的双语结构。
- 英文目录已增加 `[Switch to 中文](#fisheye_ros2-usb-鱼眼相机-ros2-驱动)` 相对锚点。
- 中文目录已增加 `[切换到 English](#fisheye_ros2-usb-fisheye-camera-ros2-driver)` 相对锚点。
- 中文内容保留原有用户说明结构，并同步补齐英文对应章节。
- `memory-bank/readme-guidelines.md` 已同步记录 README 必须保持双语结构、相对锚点切换和中英文同步更新的规范。
- `memory-bank/README.md` 已同步补充对外 README 双语结构维护规则。

## 2026-09-01

- `read_camera_node.py` 已改为通过 V4L2 后端和完整 `/dev/videoX` 路径打开相机，并请求 MJPG、配置分辨率和帧率。
- 图像和 camera info 发布器已显式使用 `RELIABLE`、`VOLATILE`、深度 10 的 QoS。
- 采集循环使用高频定时器驱动，实际读取节奏由相机出帧控制，不再按目标 FPS 二次限速。
- 已增加可动态开关的发布端 FPS 日志，参数为 `enable_fps_log` 和 `fps_log_interval`。
- 已增加自动重连：启动时设备离线会周期重试，连续 3 次读帧失败后释放设备并重新解析 alias。
- 已增加 `reconnect_interval` 参数，默认 `2.0` 秒，当前 launch 已暴露该参数和 `enable_fps_log`。
- 打开、读帧失败、重连、alias 锁冲突和 FPS 日志均包含 `usb_path`。
- `CameraResolver` 已增加 `configured_usb_path(alias)`，支持设备离线时仍读取配置路径用于重连和日志。
- 默认 `fisheye` 配置的 `usb_path` 已更新为 `1-10.1:1.0`。
- README 已同步更新中英文概述、配置示例、运行参数、QoS、FPS 日志、自动重连和故障排查说明。
- `architecture.md`、`design-document.md`、`tech-stack.md`、`implementation-plan.md` 已同步当前运行机制。

## 2026-09-08

- `read_camera_node.py` 已改为通过 ROS 参数接收 `usb_path`、`camera_name`、分辨率、帧率、话题和重连配置，不再读取 `config/cameras.yaml`。
- 设备解析改为 `CameraScanner.find_by_usb_path(usb_path)`；运行锁改为按 `usb_path` 互斥。
- `read_camera.launch.py` 已改为 `configurable_parameters` 完整参数表，并用 `ParameterValue` 传入类型化节点参数。
- launch 使用 `camera_name` 和 `camera_namespace` 设置节点名和命名空间。
- README 中英文启动示例、参数表、话题和 FAQ 已同步为 `usb_path` 参数方案。
- `architecture.md`、`design-document.md`、`implementation-plan.md`、`readme-guidelines.md` 已同步当前驱动边界。
- `usb_path` 已改回可空：空值自动选择当前 DECXIN 鱼眼；多台时选择 `/dev/videoN` 编号更小的设备。传入 `usb_path` 时仍按指定路径打开和重连。
- `CameraScanner.select_default()` 已增加，按视频设备编号数值排序选择默认相机。

## 当前验证状态

- 此轮功能代码此前已通过 Python 语法检查和 `colcon build --packages-select fisheye_ros2`。
- 已核对参数默认值、launch 暴露范围、重连阈值、QoS 和 README 中英文内容与当前代码一致。
