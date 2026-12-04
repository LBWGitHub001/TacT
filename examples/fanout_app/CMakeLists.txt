set(FANOUT_APP_SOURCES
  application.cpp
  camera_module.cpp
  detector_module.cpp
  tracker_module.cpp
  planner_module.cpp
  uart_sink_module.cpp
  info_module.cpp
  debug_module.cpp)
set(FANOUT_APP_HEADERS
  application.hpp
  camera_module.hpp
  detector_module.hpp
  tracker_module.hpp
  planner_module.hpp
  uart_sink_module.hpp
  info_module.hpp
  debug_module.hpp
  topics.hpp)

# 测试链这份静态库。
add_library(fanout_app_lib STATIC ${FANOUT_APP_SOURCES} ${FANOUT_APP_HEADERS})
target_include_directories(fanout_app_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(fanout_app_lib PUBLIC auto_aim::frame)

# 可执行文件必须自己列出全部源：CLion 当前运行配置是 fanout_app，
# 只写 main.cpp 再链接静态库时，改模块文件它不会把 target 标脏，也不会调 ninja。
if(AUTO_AIM_BUILD_EXAMPLES)
  add_executable(fanout_app main.cpp ${FANOUT_APP_SOURCES} ${FANOUT_APP_HEADERS})
  target_include_directories(fanout_app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
  target_link_libraries(fanout_app PRIVATE auto_aim::frame)
  auto_aim_add_struct_view(fanout_app fanout_app_lib fanout_app)
endif()
