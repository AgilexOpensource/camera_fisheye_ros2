from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def generate_launch_description():
    camera_alias = LaunchConfiguration("camera_alias")
    camera_fps = LaunchConfiguration("camera_fps")
    camera_height = LaunchConfiguration("camera_height")
    camera_width = LaunchConfiguration("camera_width")
    camera_frame_id = LaunchConfiguration("camera_frame_id")

    return LaunchDescription([
        DeclareLaunchArgument("camera_alias", default_value="fisheye"),
        DeclareLaunchArgument("camera_fps", default_value="30"),
        DeclareLaunchArgument("camera_height", default_value="480"),
        DeclareLaunchArgument("camera_width", default_value="640"),
        DeclareLaunchArgument("camera_frame_id", default_value="camera_fisheye"),
        Node(
            package="fisheye_ros2",
            executable="read_camera_node.py",
            output="screen",
            emulate_tty=True,
            parameters=[{
                "camera_alias": camera_alias,
                "camera_fps": camera_fps,
                "camera_height": camera_height,
                "camera_width": camera_width,
                "camera_frame_id": camera_frame_id,
            }],
        ),
    ])
