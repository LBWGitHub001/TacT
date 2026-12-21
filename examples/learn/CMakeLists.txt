function(tact_learn directory dependency expected)
  get_filename_component(lesson "${directory}" NAME)
  set(target "learn_${lesson}")
  add_library(${target}_headers INTERFACE)
  target_include_directories(${target}_headers INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/${directory}")
  target_link_libraries(${target}_headers INTERFACE tact::${dependency})
  add_executable(${target} "${directory}/main.cpp")
  target_link_libraries(${target} PRIVATE ${target}_headers)
  set_target_properties(${target} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/examples")
  tact_add_struct_view(${target} ${target}_headers ${target})
  if(TACT_BUILD_TESTS)
    add_test(NAME ${target} COMMAND "${CMAKE_COMMAND}"
      "-DPROGRAM=$<TARGET_FILE:${target}>" "-DEXPECTED=${expected}"
      -P "${PROJECT_SOURCE_DIR}/cmake/CheckTutorial.cmake")
    set_tests_properties(${target} PROPERTIES TIMEOUT 15 LABELS "tutorial;learn")
  endif()
endfunction()

function(tact_learn_args directory dependency expected extra)
  tact_learn("${directory}" "${dependency}" "${expected}")
  get_filename_component(lesson "${directory}" NAME)
  set(target "learn_${lesson}")
  if(TACT_BUILD_TESTS)
    add_test(NAME ${target}_${extra} COMMAND "${CMAKE_COMMAND}"
      "-DPROGRAM=$<TARGET_FILE:${target}>" "-DEXPECTED=${expected}"
      "-DEXTRA_ARGS=--${extra}"
      -P "${PROJECT_SOURCE_DIR}/cmake/CheckTutorial.cmake")
    set_tests_properties(${target}_${extra} PROPERTIES TIMEOUT 15 LABELS "tutorial;learn")
  endif()
endfunction()

tact_learn(01_first_run tact "ticks=1")
tact_learn(02_wiring tact "sample=7")
tact_learn(03_wakeup tact "group=A")
tact_learn(04_threads tact "offset=7")
tact_learn(05_assembly tact "calibrated=")
tact_learn(06_device tact "frame=")
tact_learn(07_dedup tact "produced=3")
tact_learn(08_pose tact "initial=")
tact_learn(09_sync tact "yaw=12")
tact_learn(10_backpressure tact "skipped=")
tact_learn(11_timeout tact "processed=")
tact_learn(12_replay tact "correction=10")
tact_learn(s1_two_modules tact "sample=")
tact_learn(s2_capture tact "frame=")
tact_learn(s3_validity tact "valid=")
tact_learn(s4_replay tact "correction=10")
tact_learn(lab_a_fanout tact "preview_n=")
tact_learn(lab_c_selector tact "main=")
tact_learn(lab_d_service tact "applied=")
tact_learn(lab_e_signal tact "captures=")
tact_learn(lab_f_plugin tact "first=")
tact_learn(lab_g_stereo tact "paired=")
tact_learn(lab_h_tracking tact "locked=")
if(TARGET tact::yaml)
  tact_learn(lab_b_params yaml "gain=")
endif()

if(TACT_BUILD_TESTS)
  add_test(NAME learn_03_wakeup_listen COMMAND "${CMAKE_COMMAND}"
    "-DPROGRAM=$<TARGET_FILE:learn_03_wakeup>" "-DEXPECTED=group=B"
    "-DEXTRA_ARGS=--group=B"
    -P "${PROJECT_SOURCE_DIR}/cmake/CheckTutorial.cmake")
  set_tests_properties(learn_03_wakeup_listen PROPERTIES TIMEOUT 15 LABELS "tutorial;learn")

  add_test(NAME learn_04_threads_process COMMAND "${CMAKE_COMMAND}"
    "-DPROGRAM=$<TARGET_FILE:learn_04_threads>" "-DEXPECTED=mode=process"
    "-DEXTRA_ARGS=--process"
    -P "${PROJECT_SOURCE_DIR}/cmake/CheckTutorial.cmake")
  set_tests_properties(learn_04_threads_process PROPERTIES TIMEOUT 15 LABELS "tutorial;learn")

  add_test(NAME learn_05_assembly_feedback COMMAND "${CMAKE_COMMAND}"
    "-DPROGRAM=$<TARGET_FILE:learn_05_assembly>" "-DEXPECTED=feedback_ok="
    "-DEXTRA_ARGS=--feedback"
    -P "${PROJECT_SOURCE_DIR}/cmake/CheckTutorial.cmake")
  set_tests_properties(learn_05_assembly_feedback PROPERTIES TIMEOUT 15 LABELS "tutorial;learn")

  add_test(NAME learn_05_assembly_isolate COMMAND "${CMAKE_COMMAND}"
    "-DPROGRAM=$<TARGET_FILE:learn_05_assembly>" "-DEXPECTED=first="
    "-DEXTRA_ARGS=--isolate"
    -P "${PROJECT_SOURCE_DIR}/cmake/CheckTutorial.cmake")
  set_tests_properties(learn_05_assembly_isolate PROPERTIES TIMEOUT 15 LABELS "tutorial;learn")

  add_test(NAME learn_07_dedup_bus COMMAND "${CMAKE_COMMAND}"
    "-DPROGRAM=$<TARGET_FILE:learn_07_dedup>" "-DEXPECTED=produced=3"
    "-DEXTRA_ARGS=--bus"
    -P "${PROJECT_SOURCE_DIR}/cmake/CheckTutorial.cmake")
  set_tests_properties(learn_07_dedup_bus PROPERTIES TIMEOUT 15 LABELS "tutorial;learn")

  add_test(NAME learn_08_pose_empty COMMAND "${CMAKE_COMMAND}"
    "-DPROGRAM=$<TARGET_FILE:learn_08_pose>" "-DEXPECTED=missing="
    "-DEXTRA_ARGS=--empty"
    -P "${PROJECT_SOURCE_DIR}/cmake/CheckTutorial.cmake")
  set_tests_properties(learn_08_pose_empty PROPERTIES TIMEOUT 15 LABELS "tutorial;learn")

  add_test(NAME learn_08_pose_unbound COMMAND "${CMAKE_COMMAND}"
    "-DPROGRAM=$<TARGET_FILE:learn_08_pose>" "-DEXPECTED=unbound"
    "-DEXTRA_ARGS=--unbound"
    -P "${PROJECT_SOURCE_DIR}/cmake/CheckTutorial.cmake")
  set_tests_properties(learn_08_pose_unbound PROPERTIES TIMEOUT 15 LABELS "tutorial;learn")

  add_test(NAME learn_10_backpressure_command COMMAND "${CMAKE_COMMAND}"
    "-DPROGRAM=$<TARGET_FILE:learn_10_backpressure>" "-DEXPECTED=confirmed="
    "-DEXTRA_ARGS=--command"
    -P "${PROJECT_SOURCE_DIR}/cmake/CheckTutorial.cmake")
  set_tests_properties(learn_10_backpressure_command PROPERTIES TIMEOUT 15 LABELS "tutorial;learn")

  add_test(NAME learn_11_timeout_slow COMMAND "${CMAKE_COMMAND}"
    "-DPROGRAM=$<TARGET_FILE:learn_11_timeout>" "-DEXPECTED=processed="
    "-DEXTRA_ARGS=--slow"
    -P "${PROJECT_SOURCE_DIR}/cmake/CheckTutorial.cmake")
  set_tests_properties(learn_11_timeout_slow PROPERTIES TIMEOUT 15 LABELS "tutorial;learn")

  add_test(NAME learn_11_timeout_delivery COMMAND "${CMAKE_COMMAND}"
    "-DPROGRAM=$<TARGET_FILE:learn_11_timeout>" "-DEXPECTED=confirmed="
    "-DEXTRA_ARGS=--delivery"
    -P "${PROJECT_SOURCE_DIR}/cmake/CheckTutorial.cmake")
  set_tests_properties(learn_11_timeout_delivery PROPERTIES TIMEOUT 15 LABELS "tutorial;learn")

  add_test(NAME learn_11_timeout_delivery_slow COMMAND "${CMAKE_COMMAND}"
    "-DPROGRAM=$<TARGET_FILE:learn_11_timeout>" "-DEXPECTED=confirmed="
    "-DEXTRA_ARGS=--delivery;--slow"
    -P "${PROJECT_SOURCE_DIR}/cmake/CheckTutorial.cmake")
  set_tests_properties(learn_11_timeout_delivery_slow PROPERTIES TIMEOUT 15 LABELS "tutorial;learn")

  add_test(NAME learn_12_replay_variant COMMAND "${CMAKE_COMMAND}"
    "-DPROGRAM=$<TARGET_FILE:learn_12_replay>" "-DEXPECTED=correction=12"
    "-DEXTRA_ARGS=--variant"
    -P "${PROJECT_SOURCE_DIR}/cmake/CheckTutorial.cmake")
  set_tests_properties(learn_12_replay_variant PROPERTIES TIMEOUT 15 LABELS "tutorial;learn")

  add_test(NAME learn_12_replay_load COMMAND "${CMAKE_COMMAND}"
    "-DPROGRAM=$<TARGET_FILE:learn_12_replay>" "-DEXPECTED=produced=4"
    "-DEXTRA_ARGS=--load"
    -P "${PROJECT_SOURCE_DIR}/cmake/CheckTutorial.cmake")
  set_tests_properties(learn_12_replay_load PROPERTIES TIMEOUT 15 LABELS "tutorial;learn")

  add_test(NAME learn_12_replay_cut COMMAND "${CMAKE_COMMAND}"
    "-DPROGRAM=$<TARGET_FILE:learn_12_replay>" "-DEXPECTED=published=0"
    "-DEXTRA_ARGS=--cut"
    -P "${PROJECT_SOURCE_DIR}/cmake/CheckTutorial.cmake")
  set_tests_properties(learn_12_replay_cut PROPERTIES TIMEOUT 15 LABELS "tutorial;learn")

  add_test(NAME learn_lab_a_fanout_off COMMAND "${CMAKE_COMMAND}"
    "-DPROGRAM=$<TARGET_FILE:learn_lab_a_fanout>" "-DEXPECTED=record_n=0"
    "-DEXTRA_ARGS=--no-record"
    -P "${PROJECT_SOURCE_DIR}/cmake/CheckTutorial.cmake")
  set_tests_properties(learn_lab_a_fanout_off PROPERTIES TIMEOUT 15 LABELS "tutorial;learn")

  if(TACT_DIAGNOSTICS STREQUAL "DEBUG")
    add_test(NAME learn_warning_W2002
      COMMAND "${CMAKE_COMMAND}" "-DPROGRAM=$<TARGET_FILE:learn_11_timeout>"
        "-DWARNING=TACT-W2002" -P "${PROJECT_SOURCE_DIR}/cmake/CheckWarning.cmake")
    set_tests_properties(learn_warning_W2002 PROPERTIES TIMEOUT 15 LABELS "learn")
    add_test(NAME learn_warning_W2005
      COMMAND "${CMAKE_COMMAND}"
        "-DPROGRAM=$<TARGET_FILE:learn_11_timeout>"
        "-DWARNING=TACT-W2005"
        "-DEXTRA_ARGS=--delivery"
        -P "${PROJECT_SOURCE_DIR}/cmake/CheckLearnWarning.cmake")
    set_tests_properties(learn_warning_W2005 PROPERTIES TIMEOUT 15 LABELS "learn")
  endif()
endif()
