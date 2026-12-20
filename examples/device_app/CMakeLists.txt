add_library(
  device_app_lib STATIC
  application.cpp
  application.hpp
  module/camera_device.hpp
  module/sink_module.hpp
  module/topics.hpp)
target_include_directories(device_app_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(device_app_lib PUBLIC tact::tact)

if(TACT_BUILD_EXAMPLES)
  add_executable(device_app main.cpp)
  target_link_libraries(device_app PRIVATE device_app_lib)
  tact_add_struct_view(device_app device_app_lib device_app)
endif()
