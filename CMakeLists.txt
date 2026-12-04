cmake_minimum_required(VERSION 3.16)
project(auto_aim_frame VERSION 0.1.0 LANGUAGES CXX)

option(AUTO_AIM_BUILD_EXAMPLES "Build example applications" ON)
option(AUTO_AIM_BUILD_TESTS "Build unit, integration, and compile-fail tests" ON)
option(AUTO_AIM_VIEW_STRUCT "Default-build example structure graphs into build/struct" ON)
option(AUTO_AIM_WITH_YAML "Enable enable_params (YAML parameter table, needs yaml-cpp)" ON)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/DumpStructView.cmake")

add_library(auto_aim_frame INTERFACE)
add_library(auto_aim::frame ALIAS auto_aim_frame)
target_include_directories(auto_aim_frame INTERFACE ${PROJECT_SOURCE_DIR})
target_compile_features(auto_aim_frame INTERFACE cxx_std_17)

find_package(Threads REQUIRED)
target_link_libraries(auto_aim_frame INTERFACE Threads::Threads)

# 可选：参数表 enable_params。框架本体不依赖 yaml-cpp，要用参数的目标链接 auto_aim::frame_yaml。
if(AUTO_AIM_WITH_YAML)
  find_package(yaml-cpp QUIET)
  if(NOT TARGET yaml-cpp::yaml-cpp AND NOT TARGET yaml-cpp)
    include(FetchContent)
    # yaml-cpp 0.8.0 的 cmake_minimum_required 过旧，CMake 4.x 需要放行。
    if(NOT DEFINED CMAKE_POLICY_VERSION_MINIMUM)
      set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
    endif()
    set(YAML_CPP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(YAML_CPP_BUILD_TOOLS OFF CACHE BOOL "" FORCE)
    set(YAML_CPP_BUILD_CONTRIB OFF CACHE BOOL "" FORCE)
    set(YAML_CPP_INSTALL OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
      yaml_cpp
      URL https://github.com/jbeder/yaml-cpp/archive/refs/tags/0.8.0.tar.gz
      URL_HASH SHA256=fbe74bbdcee21d656715688706da3c8becfd946d92cd44705cc6098bb23b3a16
      DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    FetchContent_MakeAvailable(yaml_cpp)
  endif()
  if(TARGET yaml-cpp::yaml-cpp)
    set(AUTO_AIM_YAML_TARGET yaml-cpp::yaml-cpp)
  else()
    set(AUTO_AIM_YAML_TARGET yaml-cpp)
  endif()
  add_library(auto_aim_frame_yaml INTERFACE)
  add_library(auto_aim::frame_yaml ALIAS auto_aim_frame_yaml)
  target_link_libraries(auto_aim_frame_yaml INTERFACE auto_aim_frame ${AUTO_AIM_YAML_TARGET})
  target_compile_definitions(auto_aim_frame_yaml INTERFACE CKYF_WITH_YAML=1)
endif()

# min_app_lib 给测试链接；full_app 仍受 AUTO_AIM_BUILD_EXAMPLES 控制。
add_subdirectory(examples)

if(AUTO_AIM_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
