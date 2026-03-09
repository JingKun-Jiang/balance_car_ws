cmake_minimum_required(VERSION 3.8)
project(master)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(crsf_receiver_msg REQUIRED)

# 添加头文件目录
include_directories(include)

# 添加可执行文件
add_executable(control_node 
      src/control_node.cpp
      src/main.cpp
      src/vofa_bridge.cpp
)

# 添加依赖
ament_target_dependencies(control_node 
    rclcpp 
    crsf_receiver_msg
)

# 安装头文件
install(DIRECTORY include/
  DESTINATION include/)

# 安装
install(TARGETS control_node
    DESTINATION lib/${PROJECT_NAME}
)


if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  # the following line skips the linter which checks for copyrights
  # comment the line when a copyright and license is added to all source files
  set(ament_cmake_copyright_FOUND TRUE)
  # the following line skips cpplint (only works in a git repo)
  # comment the line when this package is in a git repo and when
  # a copyright and license is added to all source files
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()