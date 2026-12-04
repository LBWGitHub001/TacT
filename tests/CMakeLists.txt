include(FetchContent)
include(GoogleTest)

set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()

FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.tar.gz
  URL_HASH SHA256=8ad598c73ad796e0d8280b082cebd82a630d73e73cd3c70057938a6501bba5d7
)
FetchContent_MakeAvailable(googletest)

function(auto_aim_gtest name)
  add_executable(${name} ${ARGN})
  target_link_libraries(${name} PRIVATE auto_aim::frame GTest::gtest_main)
  gtest_discover_tests(${name} PROPERTIES TIMEOUT 60)
endfunction()

auto_aim_gtest(port_test unit/port_test.cpp)
auto_aim_gtest(memory_test unit/memory_test.cpp)
auto_aim_gtest(bus_handle_test unit/bus_handle_test.cpp)
auto_aim_gtest(module_test unit/module_test.cpp)
auto_aim_gtest(plugin_test unit/plugin_test.cpp)
auto_aim_gtest(trigger_test unit/trigger_test.cpp)
auto_aim_gtest(task_loop_test unit/task_loop_test.cpp)
auto_aim_gtest(spin_test unit/spin_test.cpp)

auto_aim_gtest(stage_algo_test unit/stage_algo_test.cpp)
target_link_libraries(stage_algo_test PRIVATE min_app_lib)

auto_aim_gtest(min_app_test integration/min_app_test.cpp)
target_link_libraries(min_app_test PRIVATE min_app_lib)

auto_aim_gtest(port_line_test integration/port_line_test.cpp)
target_link_libraries(port_line_test PRIVATE port_line_lib)

auto_aim_gtest(fanout_app_test integration/fanout_app_test.cpp)
target_link_libraries(fanout_app_test PRIVATE fanout_app_lib)

auto_aim_gtest(continue_app_test integration/continue_app_test.cpp)
target_link_libraries(continue_app_test PRIVATE continue_app_lib)

auto_aim_gtest(full_app_test integration/full_app_test.cpp)
target_link_libraries(full_app_test PRIVATE full_app_headers)

if(TARGET auto_aim::frame_yaml)
  add_executable(param_test unit/param_test.cpp)
  target_link_libraries(param_test PRIVATE auto_aim::frame_yaml GTest::gtest_main)
  target_compile_definitions(
    param_test PRIVATE
    PARAM_TEST_YAML="${CMAKE_CURRENT_SOURCE_DIR}/data/params_test.yaml")
  gtest_discover_tests(param_test PROPERTIES TIMEOUT 60)

  if(TARGET param_app_lib)
    add_executable(param_app_test integration/param_app_test.cpp)
    target_link_libraries(param_app_test PRIVATE param_app_lib GTest::gtest_main)
    target_compile_definitions(
      param_app_test PRIVATE
      PARAM_APP_YAML="${PROJECT_SOURCE_DIR}/examples/param_app/configs/standard.yaml")
    gtest_discover_tests(param_app_test PROPERTIES TIMEOUT 60)
  endif()
endif()

function(auto_aim_compile_fail name src needle)
  add_test(
    NAME compile_fail_${name}
    COMMAND
      ${CMAKE_COMMAND}
      "-DSOURCE_FILE=${CMAKE_CURRENT_SOURCE_DIR}/${src}"
      "-DINCLUDE_DIR=${PROJECT_SOURCE_DIR}"
      "-DWORKDIR=${CMAKE_CURRENT_BINARY_DIR}/compile_fail_${name}"
      "-DNEEDLE=${needle}"
      "-DGENERATOR=${CMAKE_GENERATOR}"
      "-DMAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}"
      "-DCXX_COMPILER=${CMAKE_CXX_COMPILER}"
      -P "${PROJECT_SOURCE_DIR}/cmake/ExpectCompileFail.cmake")
endfunction()

auto_aim_compile_fail(
  input_trigger_two_in compile_fail/input_trigger_two_in.cpp "InputTrigger 恰好一个 InPort")
auto_aim_compile_fail(
  input_trigger_zero_in compile_fail/input_trigger_zero_in.cpp "InputTrigger 恰好一个 InPort")
auto_aim_compile_fail(
  app_two_out compile_fail/app_two_out.cpp "check_application Topic 必须 1-1")
auto_aim_compile_fail(
  app_two_in compile_fail/app_two_in.cpp "check_application Topic 必须 1-1")
auto_aim_compile_fail(
  app_missing_in compile_fail/app_missing_in.cpp "check_application Topic 必须 1-1")
auto_aim_compile_fail(
  app_missing_out compile_fail/app_missing_out.cpp "check_application Topic 必须 1-1")
auto_aim_compile_fail(
  app_type_mismatch compile_fail/app_type_mismatch.cpp
  "check_application 同一 Topic 的 Type 必须相同")
auto_aim_compile_fail(
  module_duplicate_topic compile_fail/module_duplicate_topic.cpp
  "同一 Module 内 Topic 不能重复")
auto_aim_compile_fail(
  pick_memory_missing compile_fail/pick_memory_missing.cpp "pick_memory 缺 Topic")
auto_aim_compile_fail(
  send_unknown_topic compile_fail/send_unknown_topic.cpp "send 未声明的 Topic")
auto_aim_compile_fail(
  bad_trigger compile_fail/bad_trigger.cpp "Trig 必须是四种 Trigger 之一")
auto_aim_compile_fail(
  bus_standalone compile_fail/bus_standalone.cpp "protected")
auto_aim_compile_fail(
  local_bus_standalone compile_fail/local_bus_standalone.cpp "protected")
auto_aim_compile_fail(
  create_local_on_app compile_fail/create_local_on_app.cpp
  "no member named|no template named")
auto_aim_compile_fail(
  get_unknown_topic compile_fail/get_unknown_topic.cpp "get 未声明的 Topic")
auto_aim_compile_fail(
  create_global_without_bus compile_fail/create_global_without_bus.cpp "no member named")
auto_aim_compile_fail(
  app_has_no_parent compile_fail/app_has_no_parent.cpp "no member named")
auto_aim_compile_fail(
  bus_readonly_put compile_fail/bus_readonly_put.cpp "no member named 'put'")
auto_aim_compile_fail(
  bus_writeonly_at compile_fail/bus_writeonly_at.cpp "no member named 'at'")
auto_aim_compile_fail(
  bus_writeonly_copy compile_fail/bus_writeonly_copy.cpp "deleted")
auto_aim_compile_fail(
  bus_readonly_upgrade compile_fail/bus_readonly_upgrade.cpp "no matching constructor|no viable")
auto_aim_compile_fail(
  bus_writeonly_from_const compile_fail/bus_writeonly_from_const.cpp "deleted")
auto_aim_compile_fail(
  param_without_enable_params compile_fail/param_without_enable_params.cpp
  "Param 需要能追溯到 enable_params")
auto_aim_compile_fail(
  param_assign compile_fail/param_assign.cpp "const")
