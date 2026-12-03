# 按设计文档从零实现的头文件库。热路径不查 Topic 名字。
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  cmake_minimum_required(VERSION 3.16)
  project(refactor_core LANGUAGES CXX)
endif()

add_library(refactor INTERFACE)
target_include_directories(refactor INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(refactor INTERFACE cxx_std_17)

find_package(Threads REQUIRED)

include(FetchContent)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG v1.14.0
)
FetchContent_MakeAvailable(googletest)

enable_testing()
include(GoogleTest)

function(refactor_gtest name)
  add_executable(${name} ${ARGN})
  target_link_libraries(${name} PRIVATE refactor GTest::gtest_main Threads::Threads)
  gtest_discover_tests(${name})
endfunction()

function(refactor_expect_compile_fail name src needle)
  set(_dir ${CMAKE_CURRENT_BINARY_DIR}/compile_fail_${name})
  file(MAKE_DIRECTORY ${_dir})
  file(WRITE ${_dir}/CMakeLists.txt
    "cmake_minimum_required(VERSION 3.16)\n"
    "project(${name} LANGUAGES CXX)\n"
    "add_executable(t \"${CMAKE_CURRENT_SOURCE_DIR}/${src}\")\n"
    "target_include_directories(t PRIVATE \"${CMAKE_CURRENT_SOURCE_DIR}\")\n"
    "target_compile_features(t PRIVATE cxx_std_17)\n")
  try_compile(
    ${name}_COMPILED
    ${_dir}/build
    ${_dir}
    ${name}
    OUTPUT_VARIABLE ${name}_LOG)
  if(${name}_COMPILED)
    message(FATAL_ERROR "compile_fail ${name} unexpectedly compiled:\n${${name}_LOG}")
  elseif(NOT "${${name}_LOG}" MATCHES "${needle}")
    message(FATAL_ERROR "compile_fail ${name} failed for the wrong reason:\n${${name}_LOG}")
  else()
    message(STATUS "compile_fail ${name}: rejected as expected")
  endif()
endfunction()

refactor_gtest(refactor_port_test tests/unit/port_test.cpp)
refactor_gtest(refactor_memory_test tests/unit/memory_test.cpp)
refactor_gtest(refactor_module_test tests/unit/module_test.cpp)
refactor_gtest(refactor_plugin_test tests/unit/plugin_test.cpp)
refactor_gtest(refactor_trigger_test tests/unit/trigger_test.cpp)
refactor_gtest(refactor_task_loop_test tests/unit/task_loop_test.cpp)

refactor_gtest(refactor_stage_algo_test tests/unit/stage_algo_test.cpp)
target_include_directories(
  refactor_stage_algo_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/examples/min_app)

add_executable(refactor_example_min_app examples/min_app/main.cpp)
target_include_directories(
  refactor_example_min_app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/examples/min_app)
target_link_libraries(refactor_example_min_app PRIVATE refactor)

refactor_gtest(refactor_min_app_test tests/integration/min_app_test.cpp)
target_include_directories(
  refactor_min_app_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/examples/min_app)

refactor_expect_compile_fail(
  input_trigger_two_in tests/compile_fail/input_trigger_two_in.cpp "InputTrigger 恰好一个 InPort")
refactor_expect_compile_fail(
  input_trigger_zero_in tests/compile_fail/input_trigger_zero_in.cpp "InputTrigger 恰好一个 InPort")
refactor_expect_compile_fail(
  app_two_out tests/compile_fail/app_two_out.cpp "check_application Topic 必须 1-1")
refactor_expect_compile_fail(
  app_two_in tests/compile_fail/app_two_in.cpp "check_application Topic 必须 1-1")
refactor_expect_compile_fail(
  pick_memory_missing tests/compile_fail/pick_memory_missing.cpp "pick_memory 缺 Topic")
refactor_expect_compile_fail(
  send_unknown_topic tests/compile_fail/send_unknown_topic.cpp "send 未声明的 Topic")
refactor_expect_compile_fail(
  bad_trigger tests/compile_fail/bad_trigger.cpp "Trig 必须是四种 Trigger 之一")
refactor_expect_compile_fail(
  bus_standalone tests/compile_fail/bus_standalone.cpp "is protected")
refactor_expect_compile_fail(
  local_bus_standalone tests/compile_fail/local_bus_standalone.cpp "is protected")
refactor_expect_compile_fail(
  create_local_on_app tests/compile_fail/create_local_on_app.cpp "has no member named")
refactor_expect_compile_fail(
  get_unknown_topic tests/compile_fail/get_unknown_topic.cpp "get 未声明的 Topic")
refactor_expect_compile_fail(
  create_global_without_bus tests/compile_fail/create_global_without_bus.cpp "has no member named")
refactor_expect_compile_fail(
  app_has_no_parent tests/compile_fail/app_has_no_parent.cpp "has no member named")
