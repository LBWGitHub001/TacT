add_library(
  min_app_lib STATIC
  application.cpp
  camera_module.cpp
  detector_module.cpp
  recorder_module.cpp
  aim_module.cpp)
target_include_directories(min_app_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(min_app_lib PUBLIC auto_aim::frame)

if(AUTO_AIM_BUILD_EXAMPLES)
  add_executable(min_app main.cpp)
  target_link_libraries(min_app PRIVATE min_app_lib)
endif()
