add_library(
  min_app_lib STATIC
  application.cpp
  application.hpp
  module/camera_module.cpp
  module/camera_module.hpp
  module/detection.hpp
  module/detector_module.cpp
  module/detector_module.hpp
  module/recorder_module.cpp
  module/recorder_module.hpp
  module/aim_module.cpp
  module/aim_module.hpp
  module/types.hpp)
target_include_directories(min_app_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(min_app_lib PUBLIC tact::tact)

if(TACT_BUILD_EXAMPLES)
  add_executable(min_app main.cpp)
  target_link_libraries(min_app PRIVATE min_app_lib)
  tact_add_struct_view(min_app min_app_lib min_app)
endif()
