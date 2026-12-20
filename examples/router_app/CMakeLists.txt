add_library(
  router_app_lib STATIC
  application.cpp
  application.hpp
  module/controller_module.hpp
  module/source_module.hpp
  module/sink_module.hpp
  module/topics.hpp)
target_include_directories(router_app_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(router_app_lib PUBLIC tact::tact)

if(TACT_BUILD_EXAMPLES)
  add_executable(router_app main.cpp)
  target_link_libraries(router_app PRIVATE router_app_lib)
  tact_add_struct_view(router_app router_app_lib router_app)
endif()
