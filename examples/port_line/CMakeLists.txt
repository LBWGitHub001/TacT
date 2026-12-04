add_library(
  port_line_lib STATIC
  application.cpp
  application.hpp
  generate_module.cpp
  generate_module.hpp
  lowpass_module.cpp
  lowpass_module.hpp
  convolve_module.cpp
  convolve_module.hpp
  topics.hpp)
target_include_directories(port_line_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(port_line_lib PUBLIC auto_aim::frame)

if(AUTO_AIM_BUILD_EXAMPLES)
  add_executable(port_line main.cpp)
  target_link_libraries(port_line PRIVATE port_line_lib)
  auto_aim_add_struct_view(port_line port_line_lib port_line)
endif()
