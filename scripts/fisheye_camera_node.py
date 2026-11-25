#!/usr/bin/env python3

from __future__ import annotations

import fcntl
import os
import re
import signal
import sys
import time

import cv2
import rclpy
from cv_bridge import CvBridge
from geometry_msgs.msg import TransformStamped
from rclpy.node import Node
from rclpy.qos import DurabilityPolicy, QoSProfile, ReliabilityPolicy
from sensor_msgs.msg import CameraInfo, Image
from tf2_ros import TransformBroadcaster

try:
    from .package_info import installed_package_version
    from .scanner import CameraScanner
except ImportError:
    from package_info import installed_package_version
    from scanner import CameraScanner


class FisheyeCameraNode(Node):

    def __init__(self):
        super().__init__("fisheye_camera_node")

        self.declare_parameter("usb_path", "")
        self.declare_parameter("camera_name", "camera_fisheye")
        self.declare_parameter("camera_fps", 30)
        self.declare_parameter("camera_height", 480)
        self.declare_parameter("camera_width", 640)
        self.declare_parameter("camera_frame_id", "")
        self.declare_parameter("image_topic", "")
        self.declare_parameter("camera_info_topic", "")
        self.declare_parameter("enable_fps_log", False)
        self.declare_parameter("fps_log_interval", 1.0)
        self.declare_parameter("reconnect_interval", 2.0)

        self.usb_path = self._param_str("usb_path")
        self.camera_name = self._safe_name(self._param_str("camera_name")) or "camera_fisheye"
        self.camera_fps = self._param_int("camera_fps")
        self.camera_height = self._param_int("camera_height")
        self.camera_width = self._param_int("camera_width")

        frame_id = self._param_str("camera_frame_id").lstrip("/")
        self.camera_frame_id = frame_id or self.camera_name

        image_topic = self._param_str("image_topic")
        info_topic = self._param_str("camera_info_topic")
        self.image_topic = image_topic or f"/{self.camera_frame_id}/color/image_raw"
        self.camera_info_topic = (
            info_topic or f"/{self.camera_frame_id}/color/camera_info"
        )

        self.bridge = CvBridge()
        self.scanner = CameraScanner()
        self.cap = None
        self.timer = None
        self.lock_file = None
        self.video_device = None
        self.usb_path_pinned = bool(self.usb_path)
        self.lock_conflict = False
        self.last_reconnect_attempt = 0.0
        self.read_failure_count = 0
        self.fps_logging_active = False
        self.fps_frame_count = 0
        self.fps_window_start = time.monotonic()

        qos = QoSProfile(
            depth=10,
            reliability=ReliabilityPolicy.RELIABLE,
            durability=DurabilityPolicy.VOLATILE,
        )

        self.image_pub = self.create_publisher(
            Image,
            self.image_topic,
            qos,
        )
        self.info_pub = self.create_publisher(
            CameraInfo,
            self.camera_info_topic,
            qos,
        )
        self.tf_broadcaster = TransformBroadcaster(self)
        self.get_logger().info(
            f"fisheye_ros2 v{installed_package_version('fisheye_ros2')}")

    def _param_str(self, name: str) -> str:
        return str(self.get_parameter(name).value).strip()

    def _param_int(self, name: str) -> int:
        return int(self.get_parameter(name).value)

    def _param_float(self, name: str) -> float:
        return float(self.get_parameter(name).value)

    def _param_bool(self, name: str) -> bool:
        value = self.get_parameter(name).value
        if isinstance(value, bool):
            return value
        if isinstance(value, (int, float)):
            return bool(value)
        return str(value).strip().lower() in ("1", "true", "yes", "on")

    @staticmethod
    def _safe_name(value: str) -> str:
        return re.sub(r"[^A-Za-z0-9_]", "_", value.strip())

    def _acquire_device_lock(self) -> bool:
        safe_path = self._safe_name(self.usb_path) or "unknown"
        path = f"/tmp/fisheye_ros2_{safe_path}.lock"

        self.lock_file = open(path, "w", encoding="utf-8")

        try:
            fcntl.flock(self.lock_file, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            self.get_logger().error(
                f"usb_path={self.usb_path} is already in use by another node"
            )
            return False

        self.lock_file.write(str(os.getpid()))
        self.lock_file.flush()
        return True

    def start(self) -> bool:
        if self.usb_path:
            if not self._acquire_device_lock():
                return False
        else:
            self.get_logger().info(
                "usb_path is empty; auto-selecting a DECXIN fisheye camera"
            )

        self.timer = self.create_timer(0.001, self.publish_frame)
        self._try_reconnect(force=True)
        return not self.lock_conflict

    def _resolve_camera(self):
        if self.usb_path:
            return self.scanner.find_by_usb_path(self.usb_path)

        cameras = self.scanner.scan()
        if not cameras:
            return None

        camera = min(
            cameras,
            key=lambda item: CameraScanner.video_index(item.device),
        )
        if len(cameras) == 1:
            self.get_logger().info(
                f"auto-selected the only camera usb_path={camera.usb_path} "
                f"device={camera.device}"
            )
        else:
            self.get_logger().info(
                f"auto-selected smallest video device among {len(cameras)} cameras "
                f"usb_path={camera.usb_path} device={camera.device}"
            )
        return camera

    def _open_camera(self, video_device: str) -> bool:
        if self.cap is not None:
            self.cap.release()

        self.cap = cv2.VideoCapture(video_device, cv2.CAP_V4L2)
        if not self.cap.isOpened():
            self.cap.release()
            self.cap = None
            self.get_logger().warning(
                f"failed to open device={video_device} usb_path={self.usb_path}"
            )
            return False

        self.cap.set(cv2.CAP_PROP_FOURCC, cv2.VideoWriter_fourcc(*"MJPG"))
        self.cap.set(cv2.CAP_PROP_FRAME_WIDTH, self.camera_width)
        self.cap.set(cv2.CAP_PROP_FRAME_HEIGHT, self.camera_height)
        self.cap.set(cv2.CAP_PROP_FPS, self.camera_fps)

        fourcc_value = int(self.cap.get(cv2.CAP_PROP_FOURCC))
        fourcc = "".join(chr((fourcc_value >> (8 * i)) & 0xFF) for i in range(4))
        actual_width = int(self.cap.get(cv2.CAP_PROP_FRAME_WIDTH))
        actual_height = int(self.cap.get(cv2.CAP_PROP_FRAME_HEIGHT))
        actual_fps = self.cap.get(cv2.CAP_PROP_FPS)
        self.get_logger().info(
            f"camera_name='{self.camera_name}' usb_path={self.usb_path} "
            f"device={video_device} opened: "
            f"{actual_width}x{actual_height} {fourcc} @ {actual_fps:.1f} FPS"
        )
        self.video_device = video_device
        self.read_failure_count = 0
        return True

    def _try_reconnect(self, force: bool = False) -> bool:
        now = time.monotonic()
        interval = max(self._param_float("reconnect_interval"), 0.1)
        if not force and now - self.last_reconnect_attempt < interval:
            return False

        self.last_reconnect_attempt = now
        usb_path_log = self.usb_path or "auto"
        self.get_logger().info(
            f"reconnect attempt camera_name='{self.camera_name}' "
            f"usb_path={usb_path_log}"
        )
        camera = self._resolve_camera()
        if camera is None:
            self.get_logger().warning(
                f"camera not found camera_name='{self.camera_name}' "
                f"usb_path={usb_path_log}; retry in {interval:.1f}s"
            )
            return False

        if not self.usb_path_pinned:
            self.usb_path = camera.usb_path
            if not self._acquire_device_lock():
                self.lock_conflict = True
                return False
            self.usb_path_pinned = True

        return self._open_camera(camera.device)

    def publish_frame(self) -> None:
        if self.lock_conflict:
            if rclpy.ok():
                rclpy.shutdown()
            return

        if self.cap is None or not self.cap.isOpened():
            self._try_reconnect()
            return

        ok, frame = self.cap.read()

        if not ok:
            self.read_failure_count += 1
            if self.read_failure_count >= 3:
                self.get_logger().warning(
                    f"camera read failed; reconnecting device={self.video_device} "
                    f"usb_path={self.usb_path}"
                )
                self.cap.release()
                self.cap = None
                self.last_reconnect_attempt = 0.0
            return

        self.read_failure_count = 0

        stamp = self.get_clock().now().to_msg()
        color_frame = self.camera_frame_id + "_color"

        image = self.bridge.cv2_to_imgmsg(frame, "bgr8")
        image.header.stamp = stamp
        image.header.frame_id = color_frame
        self.image_pub.publish(image)
        self._update_fps_log()

        info = CameraInfo()
        info.header.stamp = stamp
        info.header.frame_id = color_frame
        self.info_pub.publish(info)

        tf_msg = TransformStamped()
        tf_msg.header.stamp = stamp
        tf_msg.header.frame_id = self.camera_frame_id
        tf_msg.child_frame_id = color_frame
        tf_msg.transform.rotation.w = 1.0
        self.tf_broadcaster.sendTransform(tf_msg)

    def _update_fps_log(self) -> None:
        enabled = self._param_bool("enable_fps_log")
        now = time.monotonic()

        if not enabled:
            self.fps_logging_active = False
            return

        if not self.fps_logging_active:
            self.fps_logging_active = True
            self.fps_frame_count = 0
            self.fps_window_start = now
            return

        self.fps_frame_count += 1
        interval = max(self._param_float("fps_log_interval"), 0.1)
        elapsed = now - self.fps_window_start
        if elapsed >= interval:
            fps = self.fps_frame_count / elapsed
            self.get_logger().info(
                f"publish_fps={fps:.2f} usb_path={self.usb_path} "
                f"device={self.video_device}"
            )
            self.fps_frame_count = 0
            self.fps_window_start = now

    def cleanup(self) -> None:
        if self.cap is not None:
            self.cap.release()
            self.cap = None

        if self.lock_file is not None:
            fcntl.flock(self.lock_file, fcntl.LOCK_UN)
            self.lock_file.close()
            self.lock_file = None


node_instance = None


def signal_handler(signum, frame):
    if node_instance is not None:
        node_instance.cleanup()
    if rclpy.ok():
        rclpy.shutdown()
    sys.exit(0)


def main():
    global node_instance

    signal.signal(signal.SIGINT, signal_handler)
    signal.signal(signal.SIGTERM, signal_handler)

    rclpy.init()
    node_instance = FisheyeCameraNode()

    try:
        if not node_instance.start():
            node_instance.cleanup()
            node_instance.destroy_node()
            rclpy.shutdown()
            sys.exit(1)

        rclpy.spin(node_instance)
    finally:
        if node_instance is not None:
            node_instance.cleanup()
            node_instance.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == "__main__":
    main()
