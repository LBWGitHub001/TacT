# 模块都是头文件模板。不写进 target 的话，CLion / Ninja 改 hpp 不会重编。
set(FULL_APP_HEADERS
  algorithms.hpp
  application.hpp
  aim_detector_module.hpp
  aim_tracker_module.hpp
  bus_util.hpp
  buff_detector_module.hpp
  buff_tracker_module.hpp
  camera_switch_module.hpp
  client_module.hpp
  gimbal_controller_module.hpp
  hik_camera_module.hpp
  omni_decider_module.hpp
  omni_det_module.hpp
  pump.hpp
  self_loop.hpp
  stages.hpp
  topics.hpp
  uart_module.hpp
  usb_camera_module.hpp)

add_library(full_app_headers INTERFACE)
target_include_directories(full_app_headers INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(full_app_headers INTERFACE auto_aim::frame)
foreach(_h ${FULL_APP_HEADERS})
  target_sources(full_app_headers INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/${_h})
endforeach()

if(AUTO_AIM_BUILD_EXAMPLES)
  add_executable(full_app main.cpp)
  target_link_libraries(full_app PRIVATE full_app_headers)
  auto_aim_add_struct_view(full_app full_app_headers full_app)
endif()
