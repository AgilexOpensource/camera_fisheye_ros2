# fisheye-ros2 设计文档

## 项目目标

`fisheye-ros2` 是一个面向 ROS 2 的 DECXIN USB 鱼眼相机管理与驱动包，目标是解决该鱼眼设备 `/dev/videoX` 编号不稳定的问题，并为上层 ROS 2 节点提供稳定的相机别名到设备路径解析能力。

目标设备：

- Product：`DECXIN  CAMERA: DECXIN  CAMERA`
- VID:PID：`1bcf:2cd1`

## 核心问题

Linux 下 USB 摄像头的 `/dev/videoX` 编号可能随插拔顺序、启动顺序或系统状态变化而变化。直接在启动文件或节点参数中绑定 `/dev/video0` 等路径会导致相机错位。

## 设计目标

- 扫描系统中的 `/dev/video*` 设备。
- 读取 udev 属性，识别支持 capture 的 DECXIN 鱼眼相机。
- 过滤非目标设备，只保留 Product 为 `DECXIN  CAMERA: DECXIN  CAMERA` 且 `VID:PID` 为 `1bcf:2cd1` 的设备。
- 将设备稳定标识 `usb_path` 与用户定义别名绑定。
- 将相机配置保存到 `config/cameras.yaml`。
- 运行时通过 ROS 参数 `usb_path` 解析当前实际 `/dev/videoX`。
- 提供诊断能力，检查配置相机是否在线。
- 支持相机启动时离线和运行中断流后的自动重连。
- 提供可开关的发布端 FPS 日志，并在关键运行日志中记录 `usb_path`。
- 图像和 camera info 采用可靠 QoS，减少大图像消息在本机传输中的丢帧。

## 用户场景

- 首次部署时扫描当前 DECXIN 鱼眼相机并生成配置。
- 系统重启后根据配置自动解析相机设备路径。
- 相机缺失或 USB 位置变化时输出诊断信息。
- 相机临时断开并重新接入原 USB 位置后自动恢复发布。
- 多摄像头机器人中按语义别名引用相机，例如 `fisheye`、`front`、`left`。

## 当前范围

- DECXIN 鱼眼相机扫描。
- YAML 配置读写。
- 相机别名解析。
- 基础命令行交互与诊断。
- ROS 2 包安装配置。
- V4L2 图像采集、可靠 QoS 发布、运行时 FPS 诊断和自动重连。

## 非当前范围

- 相机标定流程。
- 图像畸变矫正算法。
- 多相机同步。
- udev 规则自动生成。
- 复杂 GUI 配置工具。
