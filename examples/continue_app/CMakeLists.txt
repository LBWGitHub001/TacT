set(CONTINUE_APP_SOURCES
  application.cpp
  module/camera_module.cpp
  module/detector_module.cpp
  module/solver_process.cpp
  module/aimer_process.cpp
  module/uart_sink_module.cpp)
set(CONTINUE_APP_HEADERS
  application.hpp
  module/camera_module.hpp
  module/detector_module.hpp
  module/solver_process.hpp
  module/aimer_process.hpp
  module/uart_sink_module.hpp
  module/topics.hpp)

# 测试链这份静态库。
add_library(continue_app_lib STATIC ${CONTINUE_APP_SOURCES} ${CONTINUE_APP_HEADERS})
target_include_directories(continue_app_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(continue_app_lib PUBLIC tact::tact)

# 可执行文件自己列出全部源：只写 main.cpp 再链静态库时，CLion 改模块文件不会重编。
if(TACT_BUILD_EXAMPLES)
  add_executable(continue_app main.cpp ${CONTINUE_APP_SOURCES} ${CONTINUE_APP_HEADERS})
  target_include_directories(continue_app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
  target_link_libraries(continue_app PRIVATE tact::tact)
  tact_add_struct_view(continue_app continue_app_lib continue_app)
endif()
