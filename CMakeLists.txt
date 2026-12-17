cmake_minimum_required(VERSION 3.16)
project(tact VERSION 0.1.0 LANGUAGES CXX)

option(TACT_BUILD_EXAMPLES "Build example applications" ON)
option(TACT_BUILD_TESTS "Build unit, integration, and compile-fail tests" ON)
option(TACT_VIEW_STRUCT "Default-build example structure graphs into build/struct" ON)
option(TACT_WITH_YAML "Enable ParaServer (YAML parameters into GlobalBus, needs yaml-cpp)" ON)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/DumpStructView.cmake")

add_library(tact INTERFACE)
add_library(tact::tact ALIAS tact)
target_include_directories(tact INTERFACE ${PROJECT_SOURCE_DIR})
target_compile_features(tact INTERFACE cxx_std_17)
set(TACT_SANITIZER "" CACHE STRING "Sanitizer for TacT targets (address or thread)")
set_property(CACHE TACT_SANITIZER PROPERTY STRINGS "" address thread)
if(NOT TACT_SANITIZER STREQUAL "")
  if(NOT TACT_SANITIZER MATCHES "^(address|thread)$" OR
     NOT CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
    message(FATAL_ERROR "TACT_SANITIZER requires address or thread and GCC/Clang")
  endif()
  target_compile_options(tact INTERFACE -g -fno-omit-frame-pointer -fsanitize=${TACT_SANITIZER})
  target_link_options(tact INTERFACE -fsanitize=${TACT_SANITIZER})
endif()

find_package(Threads REQUIRED)
target_link_libraries(tact INTERFACE Threads::Threads)

# 可选：预设 ParaServer。框架本体不依赖 yaml-cpp，要用参数的目标链接 tact::yaml。
if(TACT_WITH_YAML)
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
    set(TACT_YAML_TARGET yaml-cpp::yaml-cpp)
  else()
    set(TACT_YAML_TARGET yaml-cpp)
  endif()
  add_library(tact_yaml INTERFACE)
  add_library(tact::yaml ALIAS tact_yaml)
  target_link_libraries(tact_yaml INTERFACE tact ${TACT_YAML_TARGET})
  target_compile_definitions(tact_yaml INTERFACE TACT_WITH_YAML=1)
endif()

# min_app_lib 给测试链接；full_app 仍受 TACT_BUILD_EXAMPLES 控制。
add_subdirectory(examples)

if(TACT_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
