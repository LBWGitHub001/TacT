cmake_minimum_required(VERSION 3.16)
project(tact VERSION 2.1.0 LANGUAGES CXX)

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/tact/version.hpp" TACT_VERSION_HPP)
string(REGEX MATCH "major = ([0-9]+)" _ "${TACT_VERSION_HPP}")
set(TACT_HDR_MAJOR "${CMAKE_MATCH_1}")
string(REGEX MATCH "minor = ([0-9]+)" _ "${TACT_VERSION_HPP}")
set(TACT_HDR_MINOR "${CMAKE_MATCH_1}")
string(REGEX MATCH "patch = ([0-9]+)" _ "${TACT_VERSION_HPP}")
set(TACT_HDR_PATCH "${CMAKE_MATCH_1}")
if(NOT "${PROJECT_VERSION}" STREQUAL "${TACT_HDR_MAJOR}.${TACT_HDR_MINOR}.${TACT_HDR_PATCH}")
  message(FATAL_ERROR "CMake 项目版本 ${PROJECT_VERSION} 与 tact/version.hpp 不一致")
endif()

if(DEFINED PROJECT_IS_TOP_LEVEL)
  set(TACT_IS_TOP_LEVEL ${PROJECT_IS_TOP_LEVEL})
elseif(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
  set(TACT_IS_TOP_LEVEL ON)
else()
  set(TACT_IS_TOP_LEVEL OFF)
endif()

option(TACT_BUILD_EXAMPLES "Build example applications" ${TACT_IS_TOP_LEVEL})
option(TACT_BUILD_TESTS "Build unit, integration, and compile-fail tests" ${TACT_IS_TOP_LEVEL})
option(TACT_VIEW_STRUCT "Default-build example structure graphs into build/struct" ${TACT_IS_TOP_LEVEL})
option(TACT_WITH_YAML "Enable Parameter (YAML table into GlobalBus, needs yaml-cpp)" ON)
option(TACT_WITH_TF "Enable compile-time TF system (needs Eigen3)" OFF)
option(TACT_RUNTIME "Enable SIGINT/SIGTERM Exiter inside Application::spin()" OFF)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/DumpStructView.cmake")

add_library(tact INTERFACE)
add_library(tact::tact ALIAS tact)
target_include_directories(
  tact INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_compile_features(tact INTERFACE cxx_std_20)
set(TACT_DIAGNOSTICS "DEBUG" CACHE STRING "Diagnostics profile: OFF, DEBUG, or STRICT")
set_property(CACHE TACT_DIAGNOSTICS PROPERTY STRINGS OFF DEBUG STRICT)
if(NOT TACT_DIAGNOSTICS MATCHES "^(OFF|DEBUG|STRICT)$")
  message(FATAL_ERROR "TACT_DIAGNOSTICS must be OFF, DEBUG, or STRICT")
endif()
target_compile_definitions(tact INTERFACE TACT_DIAGNOSTICS_${TACT_DIAGNOSTICS}=1)
if(TACT_RUNTIME)
  target_compile_definitions(tact INTERFACE TACT_RUNTIME=1)
endif()
option(TACT_RUNTIME_STATS "Count distinct published/consumed port versions" OFF)
if(TACT_RUNTIME_STATS)
  target_compile_definitions(tact INTERFACE TACT_RUNTIME_STATS=1)
endif()
set(TACT_SANITIZER "" CACHE STRING "Sanitizer for TacT targets (address, thread, or undefined)")
set_property(CACHE TACT_SANITIZER PROPERTY STRINGS "" address thread undefined)
if(NOT TACT_SANITIZER STREQUAL "")
  if(NOT TACT_SANITIZER MATCHES "^(address|thread|undefined)$" OR
     NOT CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
    message(FATAL_ERROR "TACT_SANITIZER requires address, thread, or undefined and GCC/Clang")
  endif()
  target_compile_options(tact INTERFACE -g -fno-omit-frame-pointer -fsanitize=${TACT_SANITIZER})
  target_link_options(tact INTERFACE -fsanitize=${TACT_SANITIZER})
endif()

find_package(Threads REQUIRED)
target_link_libraries(tact INTERFACE Threads::Threads)

# 可选：预设 Parameter。框架本体不依赖 yaml-cpp，要用参数的目标链接 tact::yaml。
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

# 可选：编译期坐标系管理系统。框架本体不依赖 Eigen3，要用 TF 的目标链接 tact::tf。
if(TACT_WITH_TF)
  find_package(Eigen3 REQUIRED)
  add_library(tact_tf INTERFACE)
  add_library(tact::tf ALIAS tact_tf)
  target_link_libraries(tact_tf INTERFACE tact Eigen3::Eigen)
  target_compile_definitions(tact_tf INTERFACE TACT_WITH_TF=1)
endif()

if(TACT_BUILD_TESTS)
  enable_testing()
endif()
if(TACT_BUILD_EXAMPLES)
  add_subdirectory(examples)
endif()
if(TACT_BUILD_TESTS)
  add_subdirectory(tests)
endif()

install(
  TARGETS tact
  EXPORT tactTargets
  INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

install(
  DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/tact/"
  DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/tact"
  FILES_MATCHING PATTERN "*.hpp" PATTERN "*.h")

install(
  EXPORT tactTargets
  FILE tactTargets.cmake
  NAMESPACE tact::
  DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/tact")

write_basic_package_version_file(
  "${CMAKE_CURRENT_BINARY_DIR}/tactConfigVersion.cmake"
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY SameMajorVersion)

configure_package_config_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/cmake/tactConfig.cmake.in"
  "${CMAKE_CURRENT_BINARY_DIR}/tactConfig.cmake"
  INSTALL_DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/tact")

install(
  FILES
    "${CMAKE_CURRENT_BINARY_DIR}/tactConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/tactConfigVersion.cmake"
  DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/tact")
