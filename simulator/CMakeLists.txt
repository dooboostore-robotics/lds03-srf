# Simulator plugin (optional): a simulated LDS-03 that plugs into srf-simulator and exposes the same LdsBaseHardware interface
# as the real lidar. Built only where the srf-simulator target exists, so add this folder after srf-simulator:
#   add_subdirectory(<lds03-srf>/simulator ${CMAKE_CURRENT_BINARY_DIR}/lds03_srf_simulator)
# Adding it twice is safe.
if(TARGET srf_simulator::srf_simulator AND TARGET lds03_srf::lds03_srf AND NOT TARGET lds03_srf_simulator)
  add_library(lds03_srf_simulator STATIC src/hardware/simulated_lds_hardware.cpp)
  add_library(lds03_srf::simulator ALIAS lds03_srf_simulator)
  target_include_directories(lds03_srf_simulator PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
  target_link_libraries(lds03_srf_simulator PUBLIC lds03_srf::lds03_srf srf_simulator::srf_simulator)
  target_compile_features(lds03_srf_simulator PUBLIC cxx_std_20)
endif()
