# 模块都是头文件模板。不写进 target 的话，CLion / Ninja 改 hpp 不会重编。
set(FULL_APP_STR_HEADERS
  algorithms.hpp
  application.hpp
  module/aim_detector_module.hpp
  module/aim_tracker_module.hpp
  bus_util.hpp
  module/buff_detector_module.hpp
  module/buff_tracker_module.hpp
  module/camera_switch_module.hpp
  module/client_module.hpp
  parameter.hpp
  module/hik_camera.hpp
  module/omni_det_module.hpp
  pump.hpp
  module/stages.hpp
  module/types.hpp
  module/uart_module.hpp
  module/usb_camera.hpp)

add_library(full_app_str_headers INTERFACE)
target_include_directories(full_app_str_headers INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(full_app_str_headers INTERFACE tact::tact)
foreach(_h ${FULL_APP_STR_HEADERS})
  target_sources(full_app_str_headers INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/${_h})
endforeach()

if(TACT_BUILD_EXAMPLES)
  add_executable(full_app_str main.cpp)
  target_link_libraries(full_app_str PRIVATE full_app_str_headers)
  tact_add_struct_view(full_app_str full_app_str_headers full_app_str)
endif()
