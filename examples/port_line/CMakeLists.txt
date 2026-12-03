add_library(
  port_line_lib STATIC
  application.cpp
  generate_module.cpp
  lowpass_module.cpp
  convolve_module.cpp)
target_include_directories(port_line_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(port_line_lib PUBLIC auto_aim::frame)

if(AUTO_AIM_BUILD_EXAMPLES)
  add_executable(port_line main.cpp)
  target_link_libraries(port_line PRIVATE port_line_lib)
endif()
