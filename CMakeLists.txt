cmake_minimum_required(VERSION 3.8)
project(fisheye_ros2)

if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
endif()

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(ament_index_cpp REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(image_transport REQUIRED)
find_package(OpenCV REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(tf2_ros REQUIRED)

add_executable(fisheye_camera_node src/fisheye_camera_node.cpp)
ament_target_dependencies(fisheye_camera_node
  ament_index_cpp
  cv_bridge
  geometry_msgs
  image_transport
  rclcpp
  sensor_msgs
  tf2_ros
)
target_link_libraries(fisheye_camera_node ${OpenCV_LIBS})

install(TARGETS fisheye_camera_node
  DESTINATION lib/${PROJECT_NAME}
)

install(PROGRAMS 
    scripts/camera_scan.py
    scripts/camera_info_tools.py
    scripts/models.py
    scripts/package_info.py
    scripts/fisheye_camera_node.py
    scripts/resolver.py
    scripts/scanner.py
    scripts/utils.py
    scripts/yaml_manager.py
    DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY
  launch
  config
  DESTINATION share/${PROJECT_NAME}
)

ament_package()
