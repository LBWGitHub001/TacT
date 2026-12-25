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

tact_gtest(api_v2_test unit/api_v2_test.cpp)
tact_gtest(diag_test unit/diag_test.cpp)
tact_gtest(diag_stats_test unit/diag_stats_test.cpp)
target_compile_definitions(diag_stats_test PRIVATE TACT_RUNTIME_STATS=1)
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

if(TARGET tact::tf)
  tact_gtest(tf_test unit/tf_test.cpp)
  target_link_libraries(tf_test PRIVATE tact::tf)

  tact_gtest(tf_concurrency_test integration/tf_concurrency_test.cpp)
  target_link_libraries(tf_concurrency_test PRIVATE tact::tf)
endif()

tact_gtest(v2_1_improvements_test unit/v2_1_improvements_test.cpp)
if(TARGET tact::yaml)
  target_link_libraries(v2_1_improvements_test PRIVATE tact::yaml)
endif()
if(TARGET tact::tf)
  target_link_libraries(v2_1_improvements_test PRIVATE tact::tf)
endif()

tact_gtest(p1_features_test unit/p1_features_test.cpp)
if(TARGET tact::yaml)
  target_link_libraries(p1_features_test PRIVATE tact::yaml)
endif()

tact_gtest(consume_stats_test unit/consume_stats_test.cpp)
target_compile_definitions(consume_stats_test PRIVATE TACT_RUNTIME_STATS=1)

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
      "-DSINGLE_ROOT=ON"
      -P "${PROJECT_SOURCE_DIR}/cmake/ExpectCompileFail.cmake")
endfunction()

function(tact_compile_fail_multi name src needle)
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
      "-DSINGLE_ROOT=OFF"
      -P "${PROJECT_SOURCE_DIR}/cmake/ExpectCompileFail.cmake")
endfunction()

tact_compile_fail(
  input_trigger_zero_in compile_fail/input_trigger_zero_in.cpp
  "TACT-E2002")
tact_compile_fail(
  app_two_out compile_fail/app_two_out.cpp "TACT-E1003")
tact_compile_fail(
  app_two_in compile_fail/app_two_in.cpp "TACT-E1004")
tact_compile_fail(
  app_missing_in compile_fail/app_missing_in.cpp "TACT-E1002")
tact_compile_fail(
  response_missing_in compile_fail/response_missing_in.cpp "TACT-E1002")
tact_compile_fail(
  app_missing_out compile_fail/app_missing_out.cpp "TACT-E1001")
tact_compile_fail(
  app_type_mismatch compile_fail/app_type_mismatch.cpp
  "TACT-E1005")
tact_compile_fail(
  module_duplicate_topic compile_fail/module_duplicate_topic.cpp
  "TACT-E1007")
tact_compile_fail(
  pick_memory_missing compile_fail/pick_memory_missing.cpp "pick_memory 缺 Topic")
tact_compile_fail(
  send_unknown_topic compile_fail/send_unknown_topic.cpp "TACT-E1009")
tact_compile_fail(
  bad_trigger compile_fail/bad_trigger.cpp "TACT-E2001")
tact_compile_fail(
  bus_standalone compile_fail/bus_standalone.cpp "protected")
tact_compile_fail(
  local_bus_standalone compile_fail/local_bus_standalone.cpp "protected")
tact_compile_fail(
  create_local_on_app compile_fail/create_local_on_app.cpp
  "no member named|no template named")
tact_compile_fail(
  get_unknown_topic compile_fail/get_unknown_topic.cpp "TACT-E1008")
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
  "TACT-E1006")
tact_compile_fail(
  server_missing_trigger compile_fail/server_missing_trigger.cpp
  "请 include tact/trigger/input_trigger.hpp")
tact_compile_fail(
  router_enable_thread compile_fail/router_enable_thread.cpp
  "TACT-E3010")
tact_compile_fail(
  device_enable_thread compile_fail/device_enable_thread.cpp
  "TACT-E3003")
tact_compile_fail(
  device_enable_trigger compile_fail/device_enable_trigger.cpp
  "TACT-E2006")
tact_compile_fail(
  fanout_zero_out compile_fail/fanout_zero_out.cpp "DataFanout 至少一路 Out")
tact_compile_fail(
  selector_zero_in compile_fail/selector_zero_in.cpp "DataSelector 至少一路原始数据")
tact_compile_fail(
  module_init_memory compile_fail/module_init_memory.cpp "no member named")
tact_compile_fail(empty_topic compile_fail/empty_topic.cpp "TACT-E1012")
tact_compile_fail(listen_on_out compile_fail/listen_on_out.cpp "TACT-E2003")
tact_compile_fail(timer_zero compile_fail/timer_zero.cpp "TACT-E2004")
tact_compile_fail(send_on_reliable compile_fail/send_on_reliable.cpp "TACT-E1011")
tact_compile_fail(process_bad_parent compile_fail/process_bad_parent.cpp "TACT-E3001")
tact_compile_fail(send_bad_payload compile_fail/send_bad_payload.cpp "TACT-E1010")
tact_compile_fail(wait_cycle compile_fail/wait_cycle.cpp "TACT-E6001")

add_test(
  NAME layer_boundary
  COMMAND
    ${CMAKE_COMMAND}
    "-DCORE_DIR=${PROJECT_SOURCE_DIR}/tact/core"
    "-DCOMPONENT_DIR=${PROJECT_SOURCE_DIR}/tact/component"
    "-DMEMORY_DIR=${PROJECT_SOURCE_DIR}/tact/memory"
    "-DTRIGGER_DIR=${PROJECT_SOURCE_DIR}/tact/trigger"
    "-DPORT_DIR=${PROJECT_SOURCE_DIR}/tact/port"
    "-DTF_DIR=${PROJECT_SOURCE_DIR}/tact/tf"
    -P "${PROJECT_SOURCE_DIR}/cmake/CheckLayerBoundary.cmake")

if(TACT_BUILD_EXAMPLES)
  # 错误示范单独编译，并验证诊断内容。正常构建只编译修正后的版本。
  tact_compile_fail(
    learn_payload ../examples/learn/02_wiring/broken.cpp
    "TACT-E1005")
  tact_compile_fail(
    learn_depends ../examples/learn/05_assembly/broken.cpp
    "Application 缺少 Depends")
  set_tests_properties(compile_fail_learn_payload compile_fail_learn_depends
    PROPERTIES LABELS "tutorial;learn")
endif()

find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
  add_test(
    NAME doctor_catalog
    COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tact/tools/doctor.py" check)
  add_test(
    NAME doctor_explain
    COMMAND
      "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tact/tools/doctor.py" explain TACT-E1005)
  set_tests_properties(doctor_explain PROPERTIES PASS_REGULAR_EXPRESSION "TACT-E1005")
endif()

if(Python3_Interpreter_FOUND)
  add_test(NAME doctor_invalid_inputs
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/doctor_test.py")
  add_test(NAME view_struct_test
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/view_struct_test.py")
  add_test(NAME tools_view_struct_test
    COMMAND "${Python3_EXECUTABLE}" -B "${PROJECT_SOURCE_DIR}/tact/tools/test_view_struct.py")
endif()
tact_compile_fail(router_enable_trigger compile_fail/router_enable_trigger.cpp "TACT-E3004")
tact_compile_fail(initial_enable_thread compile_fail/initial_enable_thread.cpp "TACT-E3005")
tact_compile_fail(tf_cycle compile_fail/tf_cycle.cpp "TF graph contains a cycle or multiple paths")
tact_compile_fail(tf_multipath compile_fail/tf_multipath.cpp "TF graph contains a cycle or multiple paths")
tact_compile_fail(tf_disconnected compile_fail/tf_disconnected.cpp "No path between Source and Target frames")
tact_compile_fail(tf_self_loop compile_fail/tf_self_loop.cpp "TF graph contains a self-loop edge")
tact_compile_fail(tf_unregistered compile_fail/tf_unregistered.cpp "Target frame is not registered in TfGraph")
tact_compile_fail(check_application_non_component compile_fail/check_application_non_component.cpp "check_application")
if(Python3_Interpreter_FOUND)
  add_test(NAME tutorial_embedded_sources
    COMMAND "${Python3_EXECUTABLE}" -B "${CMAKE_CURRENT_SOURCE_DIR}/tutorial_sources_test.py")
  add_test(NAME verify_learn_tutorials
    COMMAND "${Python3_EXECUTABLE}" -B "${PROJECT_SOURCE_DIR}/tools/verify_tutorials.py"
      --skip-build --skip-browser --skip-mutate)
  set_tests_properties(verify_learn_tutorials PROPERTIES TIMEOUT 120 LABELS "tutorial;learn")
endif()

tact_gtest(application_assembly_test unit/application_assembly_test.cpp)
tact_compile_fail(application_cycle compile_fail/application_cycle.cpp "TACT-E6001")
tact_compile_fail(depends_cycle compile_fail/depends_cycle.cpp "Depends 存在循环依赖")
tact_compile_fail(depends_missing compile_fail/depends_missing.cpp "Application 缺少 Depends")
tact_compile_fail(depends_undeclared compile_fail/depends_undeclared.cpp "需要先声明 Depends")
tact_compile_fail(component_args compile_fail/component_args.cpp "TACT-E3009")
tact_compile_fail(application_duplicate compile_fail/application_duplicate.cpp "Application 组件类型重复")
tact_compile_fail(listen_all_missing_in compile_fail/listen_all_missing_in.cpp "TACT-E2002")
tact_compile_fail(deliver_bad_payload compile_fail/deliver_bad_payload.cpp "TACT-E1010")
