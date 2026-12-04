add_library(
  min_app_lib STATIC
  application.cpp
  application.hpp
  camera_module.cpp
  camera_module.hpp
  detector_module.cpp
  detector_module.hpp
  recorder_module.cpp
  recorder_module.hpp
  aim_module.cpp
  aim_module.hpp
  topics.hpp)
target_include_directories(min_app_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(min_app_lib PUBLIC auto_aim::frame)

if(AUTO_AIM_BUILD_EXAMPLES)
  add_executable(min_app main.cpp)
  target_link_libraries(min_app PRIVATE min_app_lib)
  auto_aim_add_struct_view(min_app min_app_lib min_app)
endif()
