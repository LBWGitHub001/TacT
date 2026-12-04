set(CONTINUE_APP_SOURCES
  application.cpp
  camera_module.cpp
  detector_module.cpp
  solver_module.cpp
  aimer_module.cpp
  uart_sink_module.cpp
  chain_loop.cpp)
set(CONTINUE_APP_HEADERS
  application.hpp
  camera_module.hpp
  detector_module.hpp
  solver_module.hpp
  aimer_module.hpp
  uart_sink_module.hpp
  chain_loop.hpp
  topics.hpp)

# 测试链这份静态库。
add_library(continue_app_lib STATIC ${CONTINUE_APP_SOURCES} ${CONTINUE_APP_HEADERS})
target_include_directories(continue_app_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(continue_app_lib PUBLIC auto_aim::frame)

# 可执行文件自己列出全部源：只写 main.cpp 再链静态库时，CLion 改模块文件不会重编。
if(AUTO_AIM_BUILD_EXAMPLES)
  add_executable(continue_app main.cpp ${CONTINUE_APP_SOURCES} ${CONTINUE_APP_HEADERS})
  target_include_directories(continue_app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
  target_link_libraries(continue_app PRIVATE auto_aim::frame)
  auto_aim_add_struct_view(continue_app continue_app_lib continue_app)
endif()
