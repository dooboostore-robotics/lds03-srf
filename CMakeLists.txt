cmake_minimum_required(VERSION 3.25)
project(lds03_srf VERSION 0.0.1 LANGUAGES CXX)

# srf_engine::srf_engine comes from the parent project, a srf-engine checkout (default: next to this repo),
# or — when neither is there — GitHub, fetched once on the first configure (SRF_ENGINE_GIT_TAG).
if(NOT TARGET srf_engine::srf_engine)
  set(SRF_ENGINE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../srf-engine" CACHE PATH "srf-engine checkout (fetched from GitHub when missing)")
  set(SRF_ENGINE_GIT_TAG "main" CACHE STRING "srf-engine branch or tag to fetch when there is no checkout")
  set(CMAKE_CXX_STANDARD 20)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
  set(SRF_BUILD_TESTS OFF)
  set(SRF_BUILD_BENCH OFF)
  if(EXISTS "${SRF_ENGINE_DIR}/CMakeLists.txt")
    add_subdirectory(${SRF_ENGINE_DIR} srf_engine_build)
  else()
    include(FetchContent)
    FetchContent_Declare(srf_engine GIT_REPOSITORY https://github.com/dooboostore-robotics/srf-engine.git GIT_TAG ${SRF_ENGINE_GIT_TAG} GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(srf_engine)
  endif()
endif()

# srf_tf::srf_tf (where the robot's own body is, for scan_filter.tf): from the parent project, or a srf-tf checkout next to this repo.
if(NOT TARGET srf_tf::srf_tf)
  set(SRF_TF_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../srf-tf" CACHE PATH "srf-tf checkout (fetched from GitHub when missing)")
  if(EXISTS "${SRF_TF_DIR}/CMakeLists.txt")
    add_subdirectory(${SRF_TF_DIR} srf_tf_build)
  else()
    include(FetchContent)
    FetchContent_Declare(srf_tf GIT_REPOSITORY https://github.com/dooboostore-robotics/srf-tf.git GIT_TAG main GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(srf_tf)
  endif()
endif()

option(LDS03_SRF_BUILD_TESTS "Build lds03_srf tests" ${PROJECT_IS_TOP_LEVEL})

# LDS-03 device (serial driver + pure packet parser) and the LaserScan sensor node.
add_library(lds03_srf STATIC
  src/hardware/lds03_hardware.cpp
  src/devices/sensor/lds03_sensor.cpp
  src/nodes/lds03_node.cpp)
add_library(lds03_srf::lds03_srf ALIAS lds03_srf)
target_include_directories(lds03_srf PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(lds03_srf PUBLIC srf_engine::srf_engine srf_tf::srf_tf)

if(LDS03_SRF_BUILD_TESTS)
  get_target_property(SRF_ENGINE_SOURCE_DIR srf_engine SOURCE_DIR)  # the engine's test framework (srf-engine/tests)
  enable_testing()
  add_executable(lds03_srf_tests tests/test_lds03_parser.cpp tests/test_lds03_node.cpp tests/test_lds03_lifecycle.cpp ${SRF_ENGINE_SOURCE_DIR}/tests/test_main.cpp)
  target_include_directories(lds03_srf_tests PRIVATE ${SRF_ENGINE_SOURCE_DIR}/tests)
  target_link_libraries(lds03_srf_tests PRIVATE lds03_srf::lds03_srf)
  target_compile_options(lds03_srf_tests PRIVATE -Wall -Wextra -Wpedantic)
  add_test(NAME lds03_srf_tests COMMAND lds03_srf_tests)
endif()

# Viewer plugins (optional): built only when the srf-viz targets exist (srf-viz added before this driver).
# App viewers built elsewhere add viz/ themselves — see README "Viewer plugins".
add_subdirectory(viz)
