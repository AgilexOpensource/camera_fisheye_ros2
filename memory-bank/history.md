# 历史记录

本文件用于记录项目协作过程中的关键提示词、AI 回答摘要、文件变更和后续注意事项，方便项目交接后由人工或 AI 恢复上下文。

## 记录规范

- 每次重要交互按时间追加记录。
- 记录用户提示词的核心意图，不需要逐字复刻隐私或无关信息。
- 记录 AI 实际完成的动作和输出摘要。
- 记录新增、修改、删除的文件路径。
- 记录发现的问题、未完成事项和后续建议。

## 2026-07-21 10:32

### 用户提示词摘要

用户要求为 `fisheye-ros2` 增加 `memory-bank` 文档目录，包含：

- `design-document.md`：设计文档。
- `tech-stack.md`：技术选型。
- `implementation-plan.md`：实现计划。
- `progress.md`：进度记录。
- `architecture.md`：架构说明。

用户说明部分文件可以为空。

### AI 回答摘要

AI 先检查了 `src/fisheye-ros2` 的项目结构和核心文件，包括：

- `CMakeLists.txt`
- `package.xml`
- `config/cameras.yaml`
- `scripts/camera_scan.py`
- `scripts/scanner.py`
- `scripts/resolver.py`
- `scripts/yaml_manager.py`
- `scripts/models.py`

随后创建 `memory-bank` 目录并写入 5 个文档。文档内容根据当前 ROS 2 包结构、USB 摄像头扫描、YAML 配置、相机别名解析和架构模块进行初始化。

### 文件变更

新增：

- `src/fisheye-ros2/memory-bank/design-document.md`

重命名：

- `src/fisheye-ros2/memory-bank/game-design-document.md` -> `src/fisheye-ros2/memory-bank/design-document.md`
- `src/fisheye-ros2/memory-bank/tech-stack.md`
- `src/fisheye-ros2/memory-bank/implementation-plan.md`
- `src/fisheye-ros2/memory-bank/progress.md`
- `src/fisheye-ros2/memory-bank/architecture.md`

### 发现事项

- `resolver.py` 调用了 `CameraScanner.find_by_usb_path()`，但初步读取的 `scanner.py` 片段中未发现该方法，需要后续确认或补充。
- `yaml_manager.py` 的 `update()` 逻辑中出现 `cam.serial == cfg.product`，需要确认是否应改为与 `cfg.serial` 比较。
- `camera_scan.py` 与模块化的 `scanner.py`、`yaml_manager.py` 存在职责重叠，后续可考虑统一入口。

### 当前状态

- `memory-bank` 初始化完成。
- 尚未修改功能代码。

## 2026-07-21 10:33

### 用户提示词摘要

用户要求再增加一个 `history` 文件，用来记录用户给 AI 的提示词以及 AI 回答的简要摘要。用户强调所有 log 和 change 都要记录，方便项目交接给别人，也方便别人继续用 AI 恢复记忆。

### AI 回答摘要

AI 创建 `memory-bank/history.md`，定义记录规范，并补录前一次创建 `memory-bank` 文档的交互、回答摘要、文件变更、发现事项和当前状态。

### 文件变更

新增：

- `src/fisheye-ros2/memory-bank/history.md`

修改：

- `src/fisheye-ros2/memory-bank/progress.md`

### 后续约定

- 后续每次重要需求、实现、修复、发现问题、文件变更，都应同步追加到 `memory-bank/history.md`。
- `progress.md` 记录当前项目状态和阶段性进度。
- `history.md` 记录完整协作脉络，优先用于交接和 AI 恢复上下文。

## 2026-07-21 10:37

### 用户提示词摘要

用户要求基于 `memory-bank` 的内容，实现一个 ROS 脚本，用于查找可 capture 的相机并输出关键信息。用户指出旧版 `camera_scan.py` 中已有相关逻辑，但希望也能通过 ROS 指令直接实现；同时指出模块化扫描入口当时无法直接 `python` 运行。用户要求代码保持简洁，能实现功能即可，并明确当时先不修改旧版 `camera_scan.py` 和 `fisheye_camera_node`，其它 Python 文件可以修改。

### AI 回答摘要

AI 检查了模块化扫描入口、`scanner.py`、`resolver.py`、`yaml_manager.py`、`models.py`、`utils.py`、`fisheye_camera_node` 和现有 memory-bank。确认主要问题是模块化扫描入口使用相对导入，普通脚本运行时没有 package 上下文；同时 `resolver.py` 调用了 `CameraScanner.find_by_usb_path()`，但 `scanner.py` 没有该方法。

AI 采用最小改动方案：当时保留旧版 `camera_scan.py` 和 `fisheye_camera_node` 不变，修复模块化脚本，使扫描入口同时支持直接 Python 执行和 ROS 2 `ros2 run` 执行。

### 文件变更

修改：

- `src/fisheye-ros2/scripts/camera_scan.py`
- `src/fisheye-ros2/scripts/scanner.py`
- `src/fisheye-ros2/scripts/resolver.py`
- `src/fisheye-ros2/scripts/yaml_manager.py`
- `src/fisheye-ros2/memory-bank/history.md`
- `src/fisheye-ros2/memory-bank/progress.md`

未修改：

- `src/fisheye-ros2/scripts/fisheye_camera_node`

### 具体实现

- 在 `camera_scan.py` 中增加导入兼容逻辑，优先使用相对导入，失败时回退为同目录普通脚本导入。
- 在 `scanner.py` 中增加 `CameraScanner.find_by_usb_path(usb_path)`，供 `resolver.py` 使用。
- 在 `resolver.py` 和 `yaml_manager.py` 中增加同样的导入兼容逻辑。
- 修正 `yaml_manager.py` 中配置更新逻辑的 serial 匹配字段，由 `cam.serial == cfg.product` 改为 `cam.serial == cfg.serial`。
- 优化 `scanner.py` 的 `print_table()`，使用动态列宽显示 `Video`、`USB Path`、`Product`、`VID:PID`、`Serial`。

### 验证记录

已执行语法检查：

```bash
python3 -m py_compile "src/fisheye-ros2/scripts/camera_scan.py" "src/fisheye-ros2/scripts/scanner.py" "src/fisheye-ros2/scripts/resolver.py" "src/fisheye-ros2/scripts/yaml_manager.py" "src/fisheye-ros2/scripts/models.py"
```

结果：通过。

已执行直接 Python 运行：

```bash
python3 "src/fisheye-ros2/scripts/camera_scan.py" list
```

结果：成功列出可 capture 摄像头，包含 `/dev/video0`、RealSense 多个视频节点和 `/dev/video8` 的 DECXIN 摄像头。

已执行 ROS 2 构建：

```bash
colcon build --packages-select fisheye_ros2
```

结果：通过。

已执行 ROS 2 指令运行：

```bash
source install/setup.bash
ros2 run fisheye_ros2 camera_scan.py list
```

结果：成功列出可 capture 摄像头及 `device`、`usb_path`、`product`、`VID:PID`、`serial`。

### 使用方式

直接 Python：

```bash
python3 src/fisheye-ros2/scripts/camera_scan.py list
```

ROS 2：

```bash
colcon build --packages-select fisheye_ros2
source install/setup.bash
ros2 run fisheye_ros2 camera_scan.py list
```

### 当前状态

- 可 capture 相机扫描功能已可直接 Python 运行。
- 可 capture 相机扫描功能已可通过 ROS 2 `ros2 run` 运行。
- `camera_scan.py` 和 `fisheye_camera_node` 保持未修改。

## 2026-07-21 10:41

### 用户提示词摘要

用户要求将 `game-design-document.md` 文件名修改为 `design-document.md`。

### AI 回答摘要

AI 将 `memory-bank/game-design-document.md` 重命名为 `memory-bank/design-document.md`，并同步更新历史记录和进度记录中的文件名引用。

### 文件变更

重命名：

- `src/fisheye-ros2/memory-bank/game-design-document.md` -> `src/fisheye-ros2/memory-bank/design-document.md`

修改：

- `src/fisheye-ros2/memory-bank/history.md`
- `src/fisheye-ros2/memory-bank/progress.md`

## 2026-07-21 10:48

### 用户提示词摘要

用户要求在 `fisheye-ros2` 中补充 README 文档，并将 README 规范写入 `memory-bank` 中，新增 README 文件规范。用户说明整体规范大致参考 `pyAgxArm`，ROS 部分参考 `agx_arm_ros`，允许 AI 补充细节。

### AI 回答摘要

AI 查找并读取了 `/home/agilex/develop/pyAgxArm/README.md` 和 `/home/agilex/develop/agx_arm_ros/README.md`，提取其文档结构特点。随后为 `fisheye-ros2` 新增中文 README，覆盖概述、环境、包结构、快速开始、USB 相机扫描、配置、launch 启动、直接运行节点、参数、话题、TF 和常见问题。同时新增 `memory-bank/readme-guidelines.md`，记录 README 写作规范和后续更新约定。

### 文件变更

新增：

- `src/fisheye-ros2/README.md`
- `src/fisheye-ros2/memory-bank/readme-guidelines.md`

修改：

- `src/fisheye-ros2/memory-bank/history.md`
- `src/fisheye-ros2/memory-bank/progress.md`

### README 覆盖内容

- ROS2 Humble/Jazzy 状态表。
- 包功能概述。
- 环境要求和 ROS 依赖。
- 包结构。
- `colcon build` 和 `source install/setup.bash`。
- `ros2 run fisheye_ros2 camera_scan.py list` 扫描命令。
- `python3 src/fisheye-ros2/scripts/camera_scan.py list` 直接运行命令。
- `config/camera_params.yaml` 和 `config/cameras.yaml` 的区别。
- `ros2 launch fisheye_ros2 camera_fisheye.launch.py`。
- `ros2 run fisheye_ros2 fisheye_camera_node` 直接运行示例。
- 节点参数表。
- 发布 topic 和 TF 说明。
- 常见问题和维护说明。

### 当前状态

- README 已初始化。
- README 维护规范已写入 memory-bank。
- 未修改功能代码。

## 2026-07-21 11:11

### 用户提示词摘要

用户指出 README 中 `camera_scan.py` 子命令说明过于简化，特别是 `export` 这类命令只写“输出环境变量形式的相机映射”不够。用户要求补充详细功能说明，说明为什么要这样用，执行后方便和哪些功能结合。

### AI 回答摘要

AI 扩展了 README 的“扫描 USB 相机”章节，在原有子命令表后新增“子命令详细说明”。针对 `list`、`init`、`update`、`check`、`resolve <alias>`、`export`、`doctor` 分别说明命令用途、使用原因、适合结合的流程或功能、示例命令和注意事项。重点补充了 `export` 与 shell `eval`、多相机脚本、非 ROS OpenCV 调试脚本的结合方式，并说明当前 `fisheye_camera_node` 接收 `camera_port` 数字而不是完整 `/dev/videoX` 字符串。

### 文件变更

修改：

- `src/fisheye-ros2/README.md`
- `src/fisheye-ros2/memory-bank/readme-guidelines.md`
- `src/fisheye-ros2/memory-bank/history.md`
- `src/fisheye-ros2/memory-bank/progress.md`

### 当前状态

- README 中 `camera_scan.py` 子命令说明已从简表扩展为详细说明。
- README 规范已补充：扫描工具子命令需要说明用途、使用原因和可结合的流程。

## 2026-07-21 14:10

### 用户提示词摘要

用户要求新增几个工具类，按输入参数类型区分：输入 `usb_path` 时可输出 `video`、`product`、`vid:pid`、`serial`；输入 `video*` 时可输出 `usb_path`、`product`、`vid:pid`、`serial`。用户要求暂时分成两个类，并且输出字段按函数分类分开，写入新的文件中。

### AI 回答摘要

AI 新增 `scripts/camera_info_tools.py`，复用现有 `CameraScanner` 扫描能力，避免重复实现 udev 解析逻辑。文件中新增两个类：`UsbPathCameraInfo` 和 `VideoCameraInfo`。每个类按字段提供独立 getter 方法，查询不到时返回 `None`。

### 文件变更

新增：

- `src/fisheye-ros2/scripts/camera_info_tools.py`

修改：

- `src/fisheye-ros2/memory-bank/history.md`
- `src/fisheye-ros2/memory-bank/progress.md`

### 新增接口

`UsbPathCameraInfo(usb_path)`：

- `get_video()`：返回当前 `/dev/videoX`。
- `get_product()`：返回产品名。
- `get_vid_pid()`：返回 `VID:PID`。
- `get_serial()`：返回序列号。

`VideoCameraInfo(video)`：

- `get_usb_path()`：返回 USB 物理路径。
- `get_product()`：返回产品名。
- `get_vid_pid()`：返回 `VID:PID`。
- `get_serial()`：返回序列号。

### 验证记录

已执行语法检查：

```bash
python3 -m py_compile "src/fisheye-ros2/scripts/camera_info_tools.py"
```

结果：通过。

已执行基础调用验证：

```bash
python3 -c 'import sys; sys.path.insert(0, "src/fisheye-ros2/scripts"); from camera_info_tools import UsbPathCameraInfo, VideoCameraInfo; by_usb = UsbPathCameraInfo("1-9.1:1.0"); by_video = VideoCameraInfo("/dev/video8"); print(by_usb.get_video(), by_usb.get_product(), by_usb.get_vid_pid(), by_usb.get_serial()); print(by_video.get_usb_path(), by_video.get_product(), by_video.get_vid_pid(), by_video.get_serial())'
```

结果：当前环境中 `1-9.1:1.0` 和 `/dev/video8` 均成功解析到 DECXIN 摄像头信息。

### 当前状态

- 新工具类已可直接 Python import 使用。
- 未修改 `camera_scan.py` 和 `fisheye_camera_node`。

## 2026-07-21 17:31

### 用户提示词摘要

用户指出扫描功能缺失，并提出多项功能要求：

- `list` 需要显示 alias 状态和 alias 名称；无 YAML 或无 alias 时显示 `none`。
- 去掉 `export` 功能。
- `init` 在已有 YAML 后需要支持两种模式：新增未 alias 的新插入相机，或覆盖重建配置。
- 新增 `read_camera_node.py`，仿照 `fisheye_camera_node`，但输入从 `camera_port` 改为 `camera_alias`。
- `read_camera_node.py` 需要读取扫描生成的 `cameras.yaml`，根据 alias 的 `usb_path` 自动查找当前可 capture 的 `/dev/video*`。
- 新节点应支持 launch，但 `cameras.yaml` 不是 ROS 参数 YAML，因此需要暂时用其它方式适配 launch。
- 需要考虑同一个 alias 重复启动时后启动节点是退出还是顶替前者。

### AI 回答摘要

AI 对扫描工具和节点能力进行了实现：

- `camera_scan.py list` 增加 `Alias` 列，从 `config/cameras.yaml` 按 `usb_path` 匹配 alias；没有配置或没有匹配时显示 `none`。
- 移除 `camera_scan.py export` 子命令。
- `camera_scan.py init` 在已有 YAML 时提示用户选择新增或覆盖。
- 新增 `scripts/read_camera_node.py`，通过 `camera_alias` 读取 `cameras.yaml`，解析当前可 capture 的 `/dev/videoX` 并发布图像、camera info 和 TF。
- 新增 `launch/read_camera.launch.py`，支持通过 launch 参数传入 `camera_alias`、帧率、分辨率和 frame id。
- 同 alias 重复启动策略确定为：后启动节点退出，不顶替前者，避免两个进程抢同一相机。
- 修复 `CameraYamlManager` 默认配置路径：源码运行读取源码 `config/cameras.yaml`，安装运行读取 ROS share 目录下的 `config/cameras.yaml`。
- 修复 `CMakeLists.txt` 安装脚本方式，改为显式列出脚本，避免 `file(GLOB)` 增量构建漏装新脚本。
- 修复 `read_camera_node.py` 信号处理，避免超时或终止时重复调用 `rclpy.shutdown()` 导致异常。

### 文件变更

新增：

- `src/fisheye-ros2/scripts/read_camera_node.py`
- `src/fisheye-ros2/launch/read_camera.launch.py`

修改：

- `src/fisheye-ros2/scripts/camera_scan.py`
- `src/fisheye-ros2/scripts/scanner.py`
- `src/fisheye-ros2/scripts/yaml_manager.py`
- `src/fisheye-ros2/CMakeLists.txt`
- `src/fisheye-ros2/README.md`
- `src/fisheye-ros2/memory-bank/readme-guidelines.md`
- `src/fisheye-ros2/memory-bank/history.md`
- `src/fisheye-ros2/memory-bank/progress.md`
- `src/fisheye-ros2/memory-bank/architecture.md`

未修改：

- `src/fisheye-ros2/scripts/fisheye_camera_node`

### 验证记录

已执行语法检查：

```bash
python3 -m py_compile "src/fisheye-ros2/scripts/camera_scan.py" "src/fisheye-ros2/scripts/scanner.py" "src/fisheye-ros2/scripts/yaml_manager.py" "src/fisheye-ros2/scripts/resolver.py" "src/fisheye-ros2/scripts/read_camera_node.py" "src/fisheye-ros2/launch/read_camera.launch.py"
```

结果：通过。

已执行源码扫描：

```bash
python3 "src/fisheye-ros2/scripts/camera_scan.py" list
```

结果：输出包含 `Alias` 列，`/dev/video8` 显示 `fisheye`，未配置相机显示 `none`。

已执行 help 检查：

```bash
python3 "src/fisheye-ros2/scripts/camera_scan.py" --help
```

结果：命令列表为 `list`、`init`、`update`、`check`、`resolve`、`doctor`，`export` 已移除。

已执行构建：

```bash
colcon build --packages-select fisheye_ros2
```

结果：通过。

已执行安装后扫描：

```bash
source install/setup.bash
ros2 run fisheye_ros2 camera_scan.py list
```

结果：安装态读取 ROS share 配置并正确显示 alias。

已执行新节点入口检查：

```bash
source install/setup.bash
ros2 run fisheye_ros2 read_camera_node.py --ros-args -p camera_alias:=__missing_alias__
```

结果：节点可执行，alias 不存在时明确报错并退出。

已执行 launch 入口检查：

```bash
source install/setup.bash
ros2 launch fisheye_ros2 read_camera.launch.py camera_alias:=__missing_alias__
```

结果：launch 可启动新节点，alias 不存在时节点明确报错并退出。

已执行真实 alias 冒烟测试：

```bash
timeout 5s bash -lc 'source "install/setup.bash" && ros2 run fisheye_ros2 read_camera_node.py --ros-args -p camera_alias:=fisheye'
```

结果：节点成功解析 `fisheye` 并打开 `/dev/video8`。OpenCV 输出 GStreamer warning，但节点打印 `alias 'fisheye' opened /dev/video8`，说明 alias 解析和相机打开路径可用。

### 当前状态

- 扫描列表已显示 alias。
- `export` 已移除。
- `init` 支持新增和覆盖两种模式。
- `read_camera_node.py` 已新增，并支持 `ros2 run` 和 `ros2 launch`。
- 同 alias 重复启动策略已实现为后启动节点退出。
- 真实 alias 冒烟测试已通过。

## 2026-07-21 17:39

### 用户提示词摘要

用户要求将 `camera_scan1` 修改为 `camera_scan`，并更新所有文档。

### AI 回答摘要

AI 将模块化扫描入口正式命名为 `scripts/camera_scan.py`，移除 `camera_scan1.py` 入口，并更新 `CMakeLists.txt`、README 和 memory-bank 文档中的命令引用。旧的 `camera_scan.py` 已不再保留，当前 `camera_scan.py` 即为支持 alias、init 新增/覆盖、移除 export 的模块化扫描工具。

### 文件变更

重命名：

- `src/fisheye-ros2/scripts/camera_scan1.py` -> `src/fisheye-ros2/scripts/camera_scan.py`

修改：

- `src/fisheye-ros2/CMakeLists.txt`
- `src/fisheye-ros2/README.md`
- `src/fisheye-ros2/memory-bank/readme-guidelines.md`
- `src/fisheye-ros2/memory-bank/history.md`
- `src/fisheye-ros2/memory-bank/progress.md`

### 当前状态

- 正式扫描命令为 `ros2 run fisheye_ros2 camera_scan.py list`。
- 直接 Python 命令为 `python3 src/fisheye-ros2/scripts/camera_scan.py list`。
- `camera_scan1.py` 不再作为源码入口或安装入口。

### 验证记录

已执行语法检查：

```bash
python3 -m py_compile "src/fisheye-ros2/scripts/camera_scan.py" "src/fisheye-ros2/scripts/scanner.py" "src/fisheye-ros2/scripts/yaml_manager.py" "src/fisheye-ros2/scripts/resolver.py"
```

结果：通过。

已执行源码入口验证：

```bash
python3 "src/fisheye-ros2/scripts/camera_scan.py" --help
python3 "src/fisheye-ros2/scripts/camera_scan.py" list
```

结果：通过，`list` 正常显示 Alias 列。

已执行构建：

```bash
colcon build --packages-select fisheye_ros2
```

结果：通过。

已执行 ROS 安装入口验证：

```bash
source install/setup.bash
ros2 run fisheye_ros2 camera_scan.py --help
ros2 run fisheye_ros2 camera_scan.py list
```

结果：通过。

已清理安装残留：

```bash
rm "install/fisheye_ros2/lib/fisheye_ros2/camera_scan1.py"
```

随后验证：

```bash
source install/setup.bash
ros2 run fisheye_ros2 camera_scan1.py list
```

结果：`No executable found`，旧入口已不可用。

## 2026-07-21 18:22

### 用户提示词摘要

用户要求将 `fisheye-ros2` 工程修改为鱼眼设备专用，目标设备信息为 `DECXIN  CAMERA: DECXIN  CAMERA`，`VID:PID=1bcf:2cd1`。用户认为代码结构不需要更改，只需要增加筛选逻辑，并要求同步修改 README 等文档、追加 history。

### AI 回答摘要

AI 保持现有代码结构不变，在 `CameraScanner` 中增加目标设备过滤逻辑。扫描器现在仍然遍历 `/dev/video*` 并读取 udev 属性，但只有同时满足以下条件的设备才会进入后续 `list/init/update/check/resolve/read_camera_node` 流程：

- 支持 capture。
- `ID_V4L_PRODUCT == DECXIN  CAMERA: DECXIN  CAMERA`。
- `ID_VENDOR_ID:ID_MODEL_ID == 1bcf:2cd1`。

同时恢复源码 `config/cameras.yaml`，默认只保留 `fisheye` alias 的 DECXIN 鱼眼配置；更新 README 和 memory-bank，将工程描述从通用 USB capture 相机调整为 DECXIN 鱼眼设备专用。

### 文件变更

新增：

- `src/fisheye-ros2/config/cameras.yaml`

修改：

- `src/fisheye-ros2/scripts/scanner.py`
- `src/fisheye-ros2/README.md`
- `src/fisheye-ros2/memory-bank/design-document.md`
- `src/fisheye-ros2/memory-bank/architecture.md`
- `src/fisheye-ros2/memory-bank/tech-stack.md`
- `src/fisheye-ros2/memory-bank/readme-guidelines.md`
- `src/fisheye-ros2/memory-bank/history.md`
- `src/fisheye-ros2/memory-bank/progress.md`

### 验证记录

已执行语法检查：

```bash
python3 -m py_compile "src/fisheye-ros2/scripts/scanner.py" "src/fisheye-ros2/scripts/camera_scan.py" "src/fisheye-ros2/scripts/resolver.py" "src/fisheye-ros2/scripts/read_camera_node.py"
```

结果：通过。

已执行源码扫描：

```bash
python3 "src/fisheye-ros2/scripts/camera_scan.py" list
```

结果：扫描结果只显示 `/dev/video8`，设备为 `DECXIN  CAMERA: DECXIN  CAMERA`，`VID:PID=1bcf:2cd1`。

已执行 alias 解析：

```bash
python3 "src/fisheye-ros2/scripts/camera_scan.py" resolve fisheye
```

结果：返回 `/dev/video8`。

已执行构建：

```bash
colcon build --packages-select fisheye_ros2
```

结果：通过。

已执行安装态扫描：

```bash
source install/setup.bash
ros2 run fisheye_ros2 camera_scan.py list
```

结果：扫描结果只显示 DECXIN 鱼眼设备。

已执行 `read_camera_node.py` 启动检查：

```bash
timeout 5s bash -lc 'source "install/setup.bash" && ros2 run fisheye_ros2 read_camera_node.py --ros-args -p camera_alias:=fisheye'
```

结果：当前已有 `read_camera_node.py`/launch 进程持有 `fisheye` alias，节点按重复 alias 策略报错退出：`camera_alias 'fisheye' is already running`。这符合当前同 alias 重复启动策略。

### 当前状态

- 代码结构未重构，只在扫描器中增加了鱼眼设备筛选。
- `camera_scan.py list` 不再显示普通 USB 摄像头或 RealSense 视频节点。
- 默认配置只保留 `fisheye` alias 的 DECXIN 鱼眼设备。

## 2026-07-22 16:53

### 用户提示词摘要

用户要求修正此前读取工程时发现的文档与当前源码不一致问题。主要不一致包括 README 和 memory 文档仍引用当前源码中不存在的旧入口：`camera_fisheye.launch.py`、`fisheye_camera_node` 和 `config/camera_params.yaml`。

### AI 回答摘要

AI 查找了 `fisheye-ros2` 中旧节点、旧 launch 和旧参数 YAML 的引用。确认旧引用主要位于 README、README 规范、架构说明、技术选型和实现计划；`history.md` 中的旧引用属于历史记录，按追加式日志原则保留不改。

随后将当前用户文档和 memory 当前状态修正为实际源码入口：`camera_scan.py`、`read_camera_node.py`、`read_camera.launch.py` 和 `config/cameras.yaml`。README 不再描述通过 `camera_port` 启动旧节点，改为说明通过 `camera_alias` 启动 `read_camera_node.py`。

### 文件变更

修改：

- `src/fisheye-ros2/README.md`
- `src/fisheye-ros2/memory-bank/readme-guidelines.md`
- `src/fisheye-ros2/memory-bank/architecture.md`
- `src/fisheye-ros2/memory-bank/tech-stack.md`
- `src/fisheye-ros2/memory-bank/implementation-plan.md`
- `src/fisheye-ros2/memory-bank/progress.md`
- `src/fisheye-ros2/memory-bank/history.md`

### 当前状态

- 当前 README 与源码入口一致，不再引用不存在的 `camera_fisheye.launch.py`、`fisheye_camera_node` 和 `config/camera_params.yaml`。
- 当前推荐启动方式为 `ros2 launch fisheye_ros2 read_camera.launch.py camera_alias:=fisheye`。
- 当前推荐节点为 `read_camera_node.py`，通过 `camera_alias` 读取 `config/cameras.yaml` 并解析实际 `/dev/videoX`。
- `history.md` 继续按追加式日志维护，未删除既有历史记录。

## 2026-07-22 16:57

### 用户提示词摘要

用户要求增加 README 规范和文档规范，明确对外文档不许出现 memory 相关内容；AI 提示和 AI 历史文档属于内部内容，不对外。同时要求为每个包编写 `.gitignore`。

### AI 回答摘要

AI 检查了 `fisheye-ros2` README 和内部规范，清理 README 中对 `memory-bank`、内部维护规范、内部设计和协作历史的对外引用。随后更新 README 规范，并新增文档规范，明确 README 和对外文档不得出现 `memory-bank`、AI 提示、AI 回答、AI 历史或内部协作记录。

同时为 `fisheye-ros2` 新增包级 `.gitignore`，忽略 Python 缓存、测试缓存、ROS/colcon 构建产物、CMake 产物、本地编辑器文件和运行日志。

### 文件变更

新增：

- `src/fisheye-ros2/.gitignore`
- `src/fisheye-ros2/memory-bank/document-guidelines.md`

修改：

- `src/fisheye-ros2/README.md`
- `src/fisheye-ros2/memory-bank/readme-guidelines.md`
- `src/fisheye-ros2/memory-bank/progress.md`
- `src/fisheye-ros2/memory-bank/history.md`

### 当前状态

- `fisheye-ros2` README 不再引用 `memory-bank` 或内部协作历史。
- 对外文档边界已写入内部 README 规范和文档规范。
- 包级 `.gitignore` 已添加。

## 2026-07-22 17:02

### 用户提示词摘要

用户指出 README 中“相机配置”部分的说明和实际不符，要求检查工作区中的指令和说明是否一致，并修正不一致处。

### AI 回答摘要

AI 核对了 `fisheye-ros2` 和 `usb_camera` 的 README、源码配置、安装态配置、launch 参数和节点参数。确认 `fisheye-ros2` README 中 `config/cameras.yaml` 示例仍使用旧 `usb_path: 1-9.1:1.0`，而当前源码和安装态配置为 `usb_path: 1-8.1:1.0`，并且源码配置包含 `vendor`、`vendor_id`、`product_id`、`serial` 字段。随后修正 README 的扫描输出示例和“相机配置”章节，并同步更新内部架构与技术栈示例。

同时发现 `fisheye-ros2/scripts/camera_scan.py --help` 仍使用通用 USB 相机描述，已改为 DECXIN 鱼眼相机语义。`usb_camera` README 的“相机配置”章节也补充了 alias、`product` 字段和可选设备识别字段说明。

### 文件变更

修改：

- `src/fisheye-ros2/README.md`
- `src/fisheye-ros2/scripts/camera_scan.py`
- `src/fisheye-ros2/memory-bank/tech-stack.md`
- `src/fisheye-ros2/memory-bank/architecture.md`
- `src/fisheye-ros2/memory-bank/progress.md`
- `src/fisheye-ros2/memory-bank/history.md`
- `src/usb_camera/README.md`
- `src/usb_camera/memory-bank/progress.md`

### 当前状态

- `fisheye-ros2` README 中的 `config/cameras.yaml` 示例已与当前源码配置一致。
- `fisheye-ros2` 命令帮助已改为 DECXIN 鱼眼相机描述。
- 历史记录中早期旧值保留为历史事实，未删除既有历史。

## 2026-07-22 17:15

### 用户提示词摘要

用户指出此前新增的 README 规范中“修改 CLI 输出、`--help` 文案、节点参数、launch 参数或 `CameraYamlManager.save()` 保存结构后，必须同步 README 和包内示例配置”过于定制，迁移到其它工程时可能不适用。用户要求将 README 规范总结为更宽泛、可复用的规则。

### AI 回答摘要

AI 将 README 规范和文档规范中的代码优先条款改为通用表述：对外文档中的命令示例、输出示例、参数说明和配置示例必须以当前工程实际行为为准；修改任何用户可见行为后都要同步 README 和包内示例文件。用户可见行为包括命令输出、帮助信息、启动参数、配置字段、默认值、话题、接口和持久化文件格式。

### 文件变更

修改：

- `src/fisheye-ros2/memory-bank/readme-guidelines.md`
- `src/fisheye-ros2/memory-bank/document-guidelines.md`
- `src/fisheye-ros2/memory-bank/progress.md`
- `src/fisheye-ros2/memory-bank/history.md`

### 当前状态

- README 规范和文档规范中的代码优先原则已抽象为可复用规则。

## 2026-07-22 17:20

### 用户提示词摘要

用户要求增加 `memory-bank` 的 README，说明每个文件的含义和存储内容。

### AI 回答摘要

AI 检查了 `src/fisheye-ros2/memory-bank` 目录，确认尚无 README。随后新增 `memory-bank/README.md`，说明该目录是内部协作与交接资料目录，并用表格说明 `design-document.md`、`architecture.md`、`tech-stack.md`、`implementation-plan.md`、`progress.md`、`history.md`、`readme-guidelines.md`、`document-guidelines.md` 的存储内容。README 还记录了维护规则，包括 `history.md` 只能追加、变更后同步进度和历史、对外文档不得引用内部协作内容、对外文档遵循代码优先原则。

### 文件变更

新增：

- `src/fisheye-ros2/memory-bank/README.md`

修改：

- `src/fisheye-ros2/memory-bank/progress.md`
- `src/fisheye-ros2/memory-bank/history.md`

### 当前状态

- `fisheye-ros2` 的 `memory-bank` 已有目录级 README，便于维护者理解每个内部文档的用途。

## 2026-07-22 17:23

### 用户提示词摘要

用户提出以每个功能包作为工程单位时，需要在包级 `.gitignore` 中增加更多本地生成文件的忽略规则，例如用 VS Code 打开 package 时自动生成的 `.vscode` 目录。

### AI 回答摘要

AI 扩展了 `fisheye-ros2` 的包级 `.gitignore`，增加对 VS Code、JetBrains、Python 虚拟环境、本地环境变量文件、工具缓存、CMake 辅助文件、Python 打包产物、ROS 本地运行数据、rosbag、系统文件、编辑器备份和临时文件的忽略规则。保留 `config/cameras.yaml` 和 `memory-bank/` 不忽略，因为它们属于包内需要维护的示例配置和内部资料。

### 文件变更

修改：

- `src/fisheye-ros2/.gitignore`
- `src/fisheye-ros2/memory-bank/progress.md`
- `src/fisheye-ros2/memory-bank/history.md`

### 当前状态

- `fisheye-ros2` 包可以作为独立工程打开，常见本地 IDE、构建、缓存和运行产物会被忽略。

## 2026-07-29 13:51

### 用户提示词摘要

用户要求读取 memory，并按照 `/home/agilex/develop/pyAgxArm/README.md` 的格式，将 README 调整为英文在上、中文在下的结构；同时要求使用相对索引跳转，并同步更新 memory 中的 README 规范。

### AI 回答摘要

AI 读取了参考项目 `/home/agilex/develop/pyAgxArm/README.md`、当前 `README.md`、`memory-bank/README.md` 和 `memory-bank/readme-guidelines.md`。随后将对外 `README.md` 改为英文完整章节在上、中文完整章节在下，中间使用 `---` 分隔。英文目录增加 `[Switch to 中文](#fisheye_ros2-usb-鱼眼相机-ros2-驱动)`，中文目录增加 `[切换到 English](#fisheye_ros2-usb-fisheye-camera-ros2-driver)`，均为同文档相对锚点。

AI 同步更新了 memory 中的 README 维护规范，明确后续 README 必须保持英文在上、中文在下，并在两种语言目录中使用相对锚点互相跳转。

### 文件变更

修改：

- `src/fisheye-ros2/README.md`
- `src/fisheye-ros2/memory-bank/README.md`
- `src/fisheye-ros2/memory-bank/readme-guidelines.md`
- `src/fisheye-ros2/memory-bank/progress.md`
- `src/fisheye-ros2/memory-bank/history.md`

### 当前状态

- 对外 README 已采用英文上方、中文下方的双语结构。
- README 目录中的中英文切换使用相对锚点。
- memory 中的 README 规范已同步更新。

## 2026-09-01 11:50

### 用户提示词摘要

用户要求按照之前建立的文档更新方案，基于当前未提交代码同步更新 `memory-bank` 和 README。

### 当前未提交功能摘要

- `read_camera_node.py` 使用 V4L2 后端按完整 `/dev/videoX` 路径打开设备，并请求 MJPG、配置分辨率和帧率。
- 图像和 camera info 发布器使用 `RELIABLE`、`VOLATILE`、深度 10 的 QoS。
- 增加发布端 FPS 统计，可通过 `enable_fps_log` 动态开关，通过 `fps_log_interval` 调整输出周期。
- 增加启动离线和运行中断流自动重连，连续 3 次读帧失败后释放设备，并按 `reconnect_interval` 重新解析 alias。
- `CameraResolver` 增加 `configured_usb_path(alias)`，设备离线时仍可获得配置中的稳定 USB 路径。
- 关键运行日志统一输出 `usb_path`，打开成功日志额外输出当前设备和协商格式。
- launch 新增 `enable_fps_log` 和 `reconnect_interval` 参数。
- 默认 `fisheye` 的 `usb_path` 更新为 `1-10.1:1.0`。

### 文档更新

- README 英文和中文章节同步增加自动重连、可靠 QoS、FPS 日志、参数和故障排查说明。
- README 扫描输出和配置示例同步当前 `usb_path: 1-10.1:1.0`。
- `architecture.md` 更新采集、发布、断流检测和重连数据流。
- `design-document.md` 更新设计目标、用户场景和当前范围。
- `tech-stack.md` 更新 V4L2、QoS、FPS 统计和重连技术说明。
- `implementation-plan.md` 增加运行稳定性增强阶段和验证要求。
- `progress.md` 追加本轮功能和文档同步状态。

### 文件变更

本轮文档修改：

- `README.md`
- `memory-bank/architecture.md`
- `memory-bank/design-document.md`
- `memory-bank/tech-stack.md`
- `memory-bank/implementation-plan.md`
- `memory-bank/progress.md`
- `memory-bank/history.md`

### 验证记录

- 功能代码在此前实现阶段已通过 Python 语法检查。
- 功能代码在此前实现阶段已通过 `colcon build --packages-select fisheye_ros2`。
- 本轮已核对文档参数、默认值、launch 暴露范围、重连阈值、QoS 和中英文内容与当前未提交代码一致，并通过 `git diff --check`。

## 2026-09-08

### 用户提示词摘要

用户要求先修改 `fisheye-ros2` 驱动，使用 ROS 参数传入多个参数，为后续拆出 manager 做准备。

### AI 回答摘要

驱动节点不再通过 `camera_alias` 读取 `cameras.yaml`，改为必填 `usb_path`，并由 launch 暴露完整参数表。扫描 CLI 仍保留，用于查找当前 USB Path。

### 文件变更

- `scripts/read_camera_node.py`
- `launch/read_camera.launch.py`
- `README.md`
- `memory-bank/architecture.md`
- `memory-bank/design-document.md`
- `memory-bank/implementation-plan.md`
- `memory-bank/readme-guidelines.md`
- `memory-bank/progress.md`
- `memory-bank/history.md`

## 2026-09-08 17:22

### 用户提示词摘要

用户要求 `usb_path` 和其它部分参数为空时默认打开一台鱼眼：单台直接打开以便裸 launch，多台选择 `/dev/video*` 编号更小的设备，并且以前的功能保持不变。

### AI 回答摘要

节点在 `usb_path` 为空时自动选择当前 DECXIN 鱼眼；选定后钉住该 `usb_path` 做重连。传入 `usb_path` 时行为与上一轮相同。

### 文件变更

- `scripts/scanner.py`
- `scripts/read_camera_node.py`
- `launch/read_camera.launch.py`
- `README.md`
- `memory-bank/architecture.md`
- `memory-bank/readme-guidelines.md`
- `memory-bank/progress.md`
- `memory-bank/history.md`
