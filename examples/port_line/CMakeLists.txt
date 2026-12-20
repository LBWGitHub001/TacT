add_library(
  port_line_lib STATIC
  application.cpp
  application.hpp
  module/generate_module.cpp
  module/generate_module.hpp
  module/lowpass_module.cpp
  module/lowpass_module.hpp
  module/convolve_module.cpp
  module/convolve_module.hpp
  module/topics.hpp)
target_include_directories(port_line_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(port_line_lib PUBLIC tact::tact)

if(TACT_BUILD_EXAMPLES)
  add_executable(port_line main.cpp)
  target_link_libraries(port_line PRIVATE port_line_lib)
  tact_add_struct_view(port_line port_line_lib port_line)
endif()
