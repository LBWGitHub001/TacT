set(PARAM_APP_SOURCES
  application.cpp
  source_module.cpp
  filter_module.cpp
  sink_module.cpp)
set(PARAM_APP_HEADERS
  application.hpp
  source_module.hpp
  filter_module.hpp
  sink_module.hpp
  topics.hpp)

# 测试链这份静态库。
add_library(param_app_lib STATIC ${PARAM_APP_SOURCES} ${PARAM_APP_HEADERS})
target_include_directories(param_app_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(param_app_lib PUBLIC auto_aim::frame_yaml)

# 可执行文件自己列出全部源：只写 main.cpp 再链静态库时，CLion 改模块文件不会重编。
if(AUTO_AIM_BUILD_EXAMPLES)
  add_executable(param_app main.cpp ${PARAM_APP_SOURCES} ${PARAM_APP_HEADERS})
  target_include_directories(param_app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
  target_link_libraries(param_app PRIVATE auto_aim::frame_yaml)
  auto_aim_add_struct_view(param_app param_app_lib param_app)
endif()
