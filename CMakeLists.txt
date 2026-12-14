cmake_minimum_required(VERSION 3.25)
project(lds03_srf VERSION 0.1.0 LANGUAGES CXX)

# srf::core comes from the parent project, or from SRF_DIR when this repo is built on its own.
if(NOT TARGET srf::core)
  set(SRF_DIR "" CACHE PATH "Path to a checkout of https://github.com/dooboostore-robotics/srf")
  if(NOT SRF_DIR)
    message(FATAL_ERROR "lds03_srf needs srf: configure with -DSRF_DIR=/path/to/srf, or add srf/engine before this project")
  endif()
  set(CMAKE_CXX_STANDARD 20)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
  set(SRF_BUILD_TESTS OFF)
  set(SRF_BUILD_BENCH OFF)
  set(SRF_BUILD_VIZ OFF)
  set(SRF_BUILD_EXAMPLES OFF)
  add_subdirectory(${SRF_DIR}/engine srf_build)
endif()

option(LDS03_SRF_BUILD_TESTS "Build lds03_srf tests" ${PROJECT_IS_TOP_LEVEL})

# LDS-03 device (serial driver + pure packet parser) and the LaserScan sensor node.
add_library(lds03_srf STATIC
  src/lds03_device.cpp
  src/lds03_sensor.cpp
  src/lds03_node.cpp)
add_library(lds03_srf::lds03_srf ALIAS lds03_srf)
target_include_directories(lds03_srf PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(lds03_srf PUBLIC srf::core)

if(LDS03_SRF_BUILD_TESTS)
  if(NOT SRF_DIR)
    message(FATAL_ERROR "lds03_srf tests use srf's test framework: configure with -DSRF_DIR=/path/to/srf")
  endif()
  enable_testing()
  add_executable(lds03_srf_tests tests/test_lds03_parser.cpp tests/test_lds03_node.cpp ${SRF_DIR}/engine/tests/test_main.cpp)
  target_include_directories(lds03_srf_tests PRIVATE ${SRF_DIR}/engine/tests)
  target_link_libraries(lds03_srf_tests PRIVATE lds03_srf::lds03_srf)
  target_compile_options(lds03_srf_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME lds03_srf_tests COMMAND lds03_srf_tests)
endif()
