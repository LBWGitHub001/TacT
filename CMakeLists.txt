cmake_minimum_required(VERSION 3.16)
project(auto_aim_frame VERSION 0.1.0 LANGUAGES CXX)

option(AUTO_AIM_BUILD_EXAMPLES "Build example applications" ON)
option(AUTO_AIM_BUILD_TESTS "Build unit, integration, and compile-fail tests" ON)

add_library(auto_aim_frame INTERFACE)
add_library(auto_aim::frame ALIAS auto_aim_frame)
target_include_directories(auto_aim_frame INTERFACE ${PROJECT_SOURCE_DIR})
target_compile_features(auto_aim_frame INTERFACE cxx_std_17)

find_package(Threads REQUIRED)
target_link_libraries(auto_aim_frame INTERFACE Threads::Threads)

if(AUTO_AIM_BUILD_EXAMPLES)
  add_subdirectory(examples)
endif()

if(AUTO_AIM_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
