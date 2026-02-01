cmake_minimum_required(VERSION 3.0.2)
project(ros_web_control)

find_package(catkin REQUIRED)

catkin_package()

# 安装Python脚本到bin目录（可执行）
catkin_install_python(PROGRAMS
  scripts/ros_web_server.py
  scripts/rtsp_to_hls.py
  DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION}
)

# 安装web静态文件到share目录
install(DIRECTORY web/
  DESTINATION ${CATKIN_PACKAGE_SHARE_DESTINATION}/web
)

# 安装launch文件
install(DIRECTORY launch/
  DESTINATION ${CATKIN_PACKAGE_SHARE_DESTINATION}/launch
  FILES_MATCHING PATTERN "*.launch"
)

