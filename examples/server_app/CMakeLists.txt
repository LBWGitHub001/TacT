add_library(
  server_app_lib STATIC
  application.cpp
  application.hpp
  module/caller_module.cpp
  module/caller_module.hpp
  module/echo_server.cpp
  module/echo_server.hpp
  module/types.hpp)
target_include_directories(server_app_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(server_app_lib PUBLIC tact::tact)

if(TACT_BUILD_EXAMPLES)
  add_executable(server_app main.cpp)
  target_link_libraries(server_app PRIVATE server_app_lib)
  tact_add_struct_view(server_app server_app_lib server_app)
endif()
