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

function(tact_gtest name)
  add_executable(${name} ${ARGN})
  target_link_libraries(${name} PRIVATE tact::tact GTest::gtest_main)
  if(TACT_SANITIZER)
    # 消毒器在进程启动时初始化，按可执行文件运行，避免构建阶段执行测试。
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES TIMEOUT 120)
  else()
    gtest_discover_tests(${name} PROPERTIES TIMEOUT 60)
  endif()
endfunction()

tact_gtest(port_test unit/port_test.cpp)
tact_gtest(binding_test unit/binding_test.cpp)
tact_gtest(concurrency_test unit/concurrency_test.cpp)
tact_gtest(port_zerocopy_test unit/port_zerocopy_test.cpp)
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU|AppleClang")
  target_compile_options(port_zerocopy_test PRIVATE -Wdeprecated)
endif()
tact_gtest(server_test unit/server_test.cpp)
tact_gtest(memory_test unit/memory_test.cpp)
tact_gtest(bus_handle_test unit/bus_handle_test.cpp)
tact_gtest(module_test unit/module_test.cpp)
tact_gtest(plugin_test unit/plugin_test.cpp)
tact_gtest(trigger_test unit/trigger_test.cpp)
tact_gtest(task_loop_test unit/task_loop_test.cpp)
tact_gtest(spin_test unit/spin_test.cpp)
tact_gtest(router_test unit/router_test.cpp)
tact_gtest(device_test unit/device_test.cpp)
tact_gtest(init_test unit/init_test.cpp)

add_subdirectory(fixtures)

tact_gtest(stage_algo_test unit/stage_algo_test.cpp)
target_link_libraries(stage_algo_test PRIVATE min_app_lib)

tact_gtest(min_app_test integration/min_app_test.cpp)
target_link_libraries(min_app_test PRIVATE min_app_lib)

tact_gtest(port_line_test integration/port_line_test.cpp)
target_link_libraries(port_line_test PRIVATE port_line_lib)

tact_gtest(fanout_app_test integration/fanout_app_test.cpp)
target_link_libraries(fanout_app_test PRIVATE fanout_app_lib)

tact_gtest(continue_app_test integration/continue_app_test.cpp)
target_link_libraries(continue_app_test PRIVATE continue_app_lib)

tact_gtest(full_app_test integration/full_app_test.cpp)
target_link_libraries(full_app_test PRIVATE full_app_headers)


tact_gtest(router_app_test integration/router_app_test.cpp)
target_link_libraries(router_app_test PRIVATE router_app_lib)

tact_gtest(device_app_test integration/device_app_test.cpp)
target_link_libraries(device_app_test PRIVATE device_app_lib)

tact_gtest(server_app_test integration/server_app_test.cpp)
target_link_libraries(server_app_test PRIVATE server_app_lib)

tact_gtest(config_path_test unit/config_path_test.cpp)

if(UNIX)
  add_executable(exiter_test unit/exiter_test.cpp)
  target_link_libraries(exiter_test PRIVATE tact::tact)
  target_compile_definitions(exiter_test PRIVATE TACT_RUNTIME=1)
  add_test(NAME exiter COMMAND exiter_test)
  set_tests_properties(exiter PROPERTIES TIMEOUT 10)
endif()

if(TARGET tact::yaml)
  tact_gtest(param_test unit/param_test.cpp)
  target_link_libraries(param_test PRIVATE tact::yaml)
  target_compile_definitions(
    param_test PRIVATE
    PARAM_TEST_YAML="${CMAKE_CURRENT_SOURCE_DIR}/data/params_test.yaml")

  if(TARGET param_app_lib)
    tact_gtest(param_app_test integration/param_app_test.cpp)
    target_link_libraries(param_app_test PRIVATE param_app_lib)
    target_compile_definitions(
      param_app_test PRIVATE
      PARAM_APP_YAML="${CMAKE_CURRENT_SOURCE_DIR}/fixtures/param_app/configs/standard.yaml")
  endif()
endif()

function(tact_compile_fail name src needle)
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

tact_compile_fail(
  input_trigger_zero_in compile_fail/input_trigger_zero_in.cpp
  "DriveTopic 必须是本 Module 的入端")
tact_compile_fail(
  app_two_out compile_fail/app_two_out.cpp "check_application Topic 必须 1-1")
tact_compile_fail(
  app_two_in compile_fail/app_two_in.cpp "check_application Topic 必须 1-1")
tact_compile_fail(
  app_missing_in compile_fail/app_missing_in.cpp "check_application Topic 必须 1-1")
tact_compile_fail(
  app_missing_out compile_fail/app_missing_out.cpp "check_application Topic 必须 1-1")
tact_compile_fail(
  app_type_mismatch compile_fail/app_type_mismatch.cpp
  "check_application 同一 Topic 的 Type 必须相同")
tact_compile_fail(
  module_duplicate_topic compile_fail/module_duplicate_topic.cpp
  "同一 Module 内 Topic 不能重复")
tact_compile_fail(
  pick_memory_missing compile_fail/pick_memory_missing.cpp "pick_memory 缺 Topic")
tact_compile_fail(
  send_unknown_topic compile_fail/send_unknown_topic.cpp "send 未声明的 Topic")
tact_compile_fail(
  bad_trigger compile_fail/bad_trigger.cpp "Trig 必须是三种 Trigger 之一")
tact_compile_fail(
  bus_standalone compile_fail/bus_standalone.cpp "protected")
tact_compile_fail(
  local_bus_standalone compile_fail/local_bus_standalone.cpp "protected")
tact_compile_fail(
  create_local_on_app compile_fail/create_local_on_app.cpp
  "no member named|no template named")
tact_compile_fail(
  get_unknown_topic compile_fail/get_unknown_topic.cpp "get 未声明的 Topic")
tact_compile_fail(
  create_global_without_bus compile_fail/create_global_without_bus.cpp "no member named")
tact_compile_fail(
  app_has_no_parent compile_fail/app_has_no_parent.cpp "no member named")
tact_compile_fail(
  bus_readonly_put compile_fail/bus_readonly_put.cpp "no member named ('put'|‘put’)")
tact_compile_fail(
  bus_writeonly_at compile_fail/bus_writeonly_at.cpp "no member named ('at'|‘at’)")
tact_compile_fail(
  bus_writeonly_copy compile_fail/bus_writeonly_copy.cpp "deleted")
tact_compile_fail(
  bus_readonly_upgrade compile_fail/bus_readonly_upgrade.cpp "no matching constructor|no viable|no matching function for call to .*ReadWrite")
tact_compile_fail(
  bus_writeonly_from_const compile_fail/bus_writeonly_from_const.cpp "deleted")
tact_compile_fail(
  create_global_without_preset_memory
  compile_fail/create_global_without_preset_memory.cpp
  "请 include tact/memory/memory.hpp")
tact_compile_fail(
  port_kind_mismatch compile_fail/port_kind_mismatch.cpp
  "同一 Topic 两端必须同种")
tact_compile_fail(
  server_missing_trigger compile_fail/server_missing_trigger.cpp
  "请 include tact/trigger/input_trigger.hpp")
tact_compile_fail(
  router_enable_thread compile_fail/router_enable_thread.cpp
  "只有 Module 可以持有线程")
tact_compile_fail(
  device_enable_thread compile_fail/device_enable_thread.cpp
  "只有 Module 可以持有线程")
tact_compile_fail(
  device_enable_trigger compile_fail/device_enable_trigger.cpp
  "只有 Module 可以持有 Trigger")
tact_compile_fail(
  fanout_zero_out compile_fail/fanout_zero_out.cpp "DataFanout 至少一路 Out")
tact_compile_fail(
  selector_zero_in compile_fail/selector_zero_in.cpp "DataSelector 至少一路原始数据")
tact_compile_fail(
  module_init_memory compile_fail/module_init_memory.cpp "no member named")

add_test(
  NAME layer_boundary
  COMMAND
    ${CMAKE_COMMAND}
    "-DCORE_DIR=${PROJECT_SOURCE_DIR}/tact/core"
    "-DCOMPONENT_DIR=${PROJECT_SOURCE_DIR}/tact/component"
    "-DMEMORY_DIR=${PROJECT_SOURCE_DIR}/tact/memory"
    "-DTRIGGER_DIR=${PROJECT_SOURCE_DIR}/tact/trigger"
    "-DPORT_DIR=${PROJECT_SOURCE_DIR}/tact/port"
    -P "${PROJECT_SOURCE_DIR}/cmake/CheckLayerBoundary.cmake")

if(TARGET tact::omniscope)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  add_test(
    NAME omniscope_params_e2e
    COMMAND ${Python3_EXECUTABLE}
      "${CMAKE_CURRENT_SOURCE_DIR}/integration/omniscope_params_e2e.py"
      $<TARGET_FILE:omniscope_params>)
  set_tests_properties(omniscope_params_e2e PROPERTIES TIMEOUT 45 RUN_SERIAL TRUE)
endif()

if(TACT_BUILD_EXAMPLES)
  # 错误示范单独编译，并验证诊断内容。正常构建只编译修正后的版本。
  tact_compile_fail(
    tutorial_payload ../examples/debugging/29_payload/broken.cpp
    "check_application 同一 Topic 的 Type 必须相同")
  tact_compile_fail(
    tutorial_duplicate ../examples/debugging/30_duplicate/broken.cpp
    "check_application Topic 必须 1-1")
  set_tests_properties(compile_fail_tutorial_payload compile_fail_tutorial_duplicate
    PROPERTIES LABELS tutorial)
endif()
