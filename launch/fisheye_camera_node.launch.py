from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, OpaqueFunction
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node
from launch_ros.parameter_descriptions import ParameterValue


configurable_parameters = [
    {'name': 'camera_name', 'default': 'camera_fisheye',
     'description': 'ROS node name'},
    {'name': 'camera_namespace', 'default': '',
     'description': 'ROS namespace for the camera node'},
    {'name': 'usb_path', 'default': '',
     'description': 'Stable USB path used to resolve /dev/videoX; empty auto-selects'},
    {'name': 'camera_fps', 'default': '30',
     'description': 'Requested capture frame rate'},
    {'name': 'camera_height', 'default': '480',
     'description': 'Requested image height'},
    {'name': 'camera_width', 'default': '640',
     'description': 'Requested image width'},
    {'name': 'camera_frame_id', 'default': '',
     'description': 'TF frame prefix; empty uses camera_name'},
    {'name': 'image_topic', 'default': '',
     'description': 'Image topic; empty uses /<frame>/color/image_raw'},
    {'name': 'camera_info_topic', 'default': '',
     'description': 'Camera info topic; empty uses /<frame>/color/camera_info'},
    {'name': 'enable_fps_log', 'default': 'false',
     'description': 'Enable periodic publisher-side FPS logs'},
    {'name': 'fps_log_interval', 'default': '1.0',
     'description': 'FPS log interval in seconds'},
    {'name': 'reconnect_interval', 'default': '2.0',
     'description': 'Reconnect retry interval in seconds'},
    {'name': 'use_image_transport', 'default': 'false',
     'description': 'Publish with image_transport so plugins such as vaapi_compress can run'},
    {'name': 'image_transport_plugins',
     'default': 'image_transport/raw,image_transport/vaapi_compress',
     'description': 'Comma-separated publisher plugins used when use_image_transport is true'},
    {'name': 'log_level', 'default': 'info',
     'description': 'Node log level [debug|info|warn|error|fatal]'},
    {'name': 'output', 'default': 'screen',
     'description': 'Node output [screen|log]'},
]

NODE_PARAMETER_TYPES = {
    'usb_path': str,
    'camera_name': str,
    'camera_fps': int,
    'camera_height': int,
    'camera_width': int,
    'camera_frame_id': str,
    'image_topic': str,
    'camera_info_topic': str,
    'enable_fps_log': bool,
    'fps_log_interval': float,
    'reconnect_interval': float,
    'use_image_transport': bool,
    'image_transport_plugins': str,
}


def declare_configurable_parameters(parameters):
    return [
        DeclareLaunchArgument(
            param['name'],
            default_value=param['default'],
            description=param['description'],
        )
        for param in parameters
    ]


def node_parameters():
    return [{
        name: ParameterValue(LaunchConfiguration(name), value_type=value_type)
        for name, value_type in NODE_PARAMETER_TYPES.items()
    }]


def launch_setup(context):
    return [
        Node(
            package='fisheye_ros2',
            executable='fisheye_camera_node',
            name=LaunchConfiguration('camera_name'),
            namespace=LaunchConfiguration('camera_namespace'),
            output=LaunchConfiguration('output').perform(context),
            emulate_tty=True,
            parameters=node_parameters(),
            arguments=[
                '--ros-args',
                '--log-level',
                LaunchConfiguration('log_level'),
            ],
        ),
    ]


def generate_launch_description():
    return LaunchDescription(
        declare_configurable_parameters(configurable_parameters) + [
            OpaqueFunction(function=launch_setup),
        ]
    )
