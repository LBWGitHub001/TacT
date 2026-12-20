set(FANOUT_APP_SOURCES
  application.cpp
  module/camera_module.cpp
  module/detector_module.cpp
  module/tracker_module.cpp
  module/planner_module.cpp
  module/uart_sink_module.cpp
  module/info_module.cpp
  module/debug_module.cpp)
set(FANOUT_APP_HEADERS
  application.hpp
  module/camera_module.hpp
  module/detector_module.hpp
  module/tracker_module.hpp
  module/planner_module.hpp
  module/uart_sink_module.hpp
  module/info_module.hpp
  module/debug_module.hpp
  module/topics.hpp)

# 测试链这份静态库。
add_library(fanout_app_lib STATIC ${FANOUT_APP_SOURCES} ${FANOUT_APP_HEADERS})
target_include_directories(fanout_app_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(fanout_app_lib PUBLIC tact::tact)

# 可执行文件必须自己列出全部源：CLion 当前运行配置是 fanout_app，
# 只写 main.cpp 再链接静态库时，改模块文件它不会把 target 标脏，也不会调 ninja。
if(TACT_BUILD_EXAMPLES)
  add_executable(fanout_app main.cpp ${FANOUT_APP_SOURCES} ${FANOUT_APP_HEADERS})
  target_include_directories(fanout_app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
  target_link_libraries(fanout_app PRIVATE tact::tact)
  tact_add_struct_view(fanout_app fanout_app_lib fanout_app)
endif()
