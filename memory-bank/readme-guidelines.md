# README 规范

本文件记录 `fisheye-ros2` README 的写作规范，方便后续维护者保持文档风格一致。

## 参考风格

- `pyAgxArm/README.md`：参考其用户指南结构，包含概述、目录、环境、安装、快速开始、注意事项和联系/维护入口。
- `agx_arm_ros/README.md`：参考其 ROS2 驱动说明结构，包含 ROS 版本状态、快速开始、依赖安装、编译 source、launch 启动、直接运行节点、参数表、话题说明和故障排查。

## 基本原则

- README 面向最终用户，应优先说明如何安装、运行和排障。
- `memory-bank` 面向项目交接，应记录设计、架构、实现计划、历史和规范。
- README 是对外文档，不得出现 `memory-bank`、AI 提示、AI 回答、AI 历史或内部协作记录。
- README 的包结构示例不得列出 `memory-bank` 等内部目录。
- README 的维护说明不得引导外部用户查看内部协作文档。
- README 遵循代码优先原则：命令示例、输出示例、参数说明和配置示例必须以当前工程的实际行为为准。
- 修改任何用户可见行为后，必须同步 README 和包内示例文件；用户可见行为包括命令输出、帮助信息、启动参数、配置字段、默认值、话题、接口和持久化文件格式。
- README 中的命令必须尽量可直接复制执行。
- README 应明确当前功能边界，避免承诺尚未实现的能力。
- 涉及硬件的参数必须说明如何根据实际设备替换。
- README 必须明确本工程专用于 DECXIN 鱼眼设备：`Product=DECXIN  CAMERA: DECXIN  CAMERA`，`VID:PID=1bcf:2cd1`。
- README 必须采用英文在上、中文在下的双语结构，参考 `pyAgxArm/README.md`。
- 英文目录必须提供相对锚点跳转到中文标题，例如 `[Switch to 中文](#fisheye_ros2-usb-鱼眼相机-ros2-驱动)`。
- 中文目录必须提供相对锚点跳转到英文标题，例如 `[切换到 English](#fisheye_ros2-usb-fisheye-camera-ros2-driver)`。

## 推荐结构

`fisheye-ros2/README.md` 推荐保持以下章节顺序，并在英文完整章节之后用 `---` 分隔中文完整章节：

1. 英文标题。
2. 英文 ROS 版本状态表。
3. 英文概述。
4. 英文目录，第一项为切换到中文的相对锚点。
5. 英文环境要求。
6. 英文包结构。
7. 英文快速开始。
8. 英文扫描 DECXIN 鱼眼相机。
9. 英文相机配置。
10. 英文启动相机节点。
11. 英文节点参数。
12. 英文发布话题和 TF。
13. 英文常见问题。
14. 英文维护说明。
15. 分隔线 `---`。
16. 中文标题。
17. 中文 ROS 版本状态表。
18. 中文概述。
19. 中文目录，第一项为切换到 English 的相对锚点。
20. 中文环境要求。
21. 中文包结构。
22. 中文快速开始。
23. 中文扫描 DECXIN 鱼眼相机。
24. 中文相机配置。
25. 中文启动相机节点。
26. 中文节点参数。
27. 中文发布话题和 TF。
28. 中文常见问题。
29. 中文维护说明。

## ROS 文档要求

ROS 相关内容应至少包含：

- 支持的 ROS2 发行版。
- 构建命令，例如 `colcon build --packages-select fisheye_ros2`。
- source 命令，例如 `source install/setup.bash`。
- launch 启动命令。
- `ros2 run` 直接运行命令。
- 节点参数表。
- 发布 topic 表。
- TF 关系说明。
- 常见启动失败原因。

## 相机扫描说明要求

涉及扫描工具时，应说明：

- 推荐命令：`ros2 run fisheye_ros2 camera_scan.py list`。
- 直接 Python 命令：`python3 src/fisheye-ros2/scripts/camera_scan.py list`。
- 输出字段：`Video`、`Alias`、`USB Path`、`Product`、`VID:PID`、`Serial`。
- 扫描结果只应包含目标鱼眼设备：`DECXIN  CAMERA: DECXIN  CAMERA` / `1bcf:2cd1`。
- `USB Path` 与物理 USB 接口有关，换接口后可能变化。
- 多个同型号且无唯一序列号的相机需要固定 USB 口。
- 每个子命令不能只写一句话，应说明用途、为什么使用、适合和哪些流程或功能组合。
- `list` 必须说明 Alias 列的来源：来自 `config/cameras.yaml`，无配置或未匹配时显示 `none`。
- `init` 必须说明已有 YAML 时的两种模式：新增未配置相机、覆盖重建配置。
- `resolve` 必须说明返回当前实际 `/dev/videoX`，可用于调试、部署脚本和确认 alias 解析结果。

## 配置说明要求

README 中应说明当前实际配置文件：

- `config/cameras.yaml`：用于相机别名、扫描诊断和 USB path 映射。相机节点不再读取该文件。

README 应明确说明：

- `read_camera_node.py` 通过参数 `usb_path` 自动解析当前可 capture 的 `/dev/videoX`。
- `cameras.yaml` 不是 ROS parameter YAML，不要直接作为节点参数文件传入。
- `cameras.yaml` 默认示例应只包含 DECXIN 鱼眼设备，不应包含普通 USB 摄像头。
- 当前源码中不存在 `camera_fisheye.launch.py`、`fisheye_camera_node` 或 `config/camera_params.yaml` 时，README 不得引用这些入口。
- 配置示例必须体现当前代码实际读取、生成或保存的字段；如果配置生成流程会写入可选字段，README 和包内示例配置也要体现这些字段。

## 多节点说明要求

涉及 `read_camera_node.py` 时，应说明：

- 推荐参数是 `usb_path`，同时传入采集参数；`usb_path` 为空时可直接 launch，自动选择一台鱼眼。
- 支持多个不同 `usb_path` 节点同时运行。
- 同一个 `usb_path` 重复启动时，后启动的节点会退出，不会顶替前一个节点。
- launch 示例使用 `read_camera.launch.py usb_path:=1-10.1:1.0`。

## 语言风格

- 当前 README 采用英文在上、中文在下的双语结构；新增或修改用户可见内容时，两种语言必须同步更新。
- 英文和中文目录应使用 Markdown 相对锚点进行同文档跳转，不使用绝对链接。
- 章节标题保持简洁，尽量使用用户熟悉的 ROS 术语。
- 命令使用 fenced code block，并标注 `bash`。
- YAML 示例使用 fenced code block，并标注 `yaml`。
- 命令输出示例使用 fenced code block，并标注 `text`，内容应从当前实际输出抽取或等价反映当前格式。
- 表格字段尽量短，说明文字清晰。
- 注意事项应直接说明影响和解决方式。

## 更新约定

当以下内容变化时，必须同步更新 README：

- 包名、可执行文件名、launch 文件名变化。
- 节点参数变化。
- topic 或 TF 名称变化。
- 配置文件路径或字段变化。
- 相机扫描命令或输出字段变化。
- 支持的 ROS2 发行版变化。
- 构建、安装或依赖方式变化。
- 任意对用户可见的命令、接口、输出、配置或默认行为变化。

更新 README 后，也应同步记录到：

- `memory-bank/history.md`
- `memory-bank/progress.md`
