cmake_minimum_required(VERSION 3.0.2)
project(indoor_rover)
find_package(catkin REQUIRED)
catkin_package()
catkin_install_python(PROGRAMS scripts/imu.py scripts/odom.py scripts/guard.py
  DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION})
install(DIRECTORY launch config navigation DESTINATION ${CATKIN_PACKAGE_SHARE_DESTINATION})
