function(tact_project directory dependency expected)
  get_filename_component(name "${directory}" NAME)
  set(target "project_${name}")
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
    set_tests_properties(${target} PROPERTIES TIMEOUT 15 LABELS "tutorial;projects")
  endif()
endfunction()

if(TARGET tact::yaml)
  tact_project(01_infantry_aim yaml "correction=10")
endif()
tact_project(02_energy_rune tact "hits=")
tact_project(03_radar_station tact "paired=")
tact_project(04_gimbal_chassis tact "gimbal=")
if(TARGET tact::yaml)
  tact_project(05_referee_station yaml "phase=")
endif()

if(TACT_BUILD_TESTS)
  if(TARGET project_01_infantry_aim)
    add_test(NAME project_01_infantry_aim_cut COMMAND "${CMAKE_COMMAND}"
      "-DPROGRAM=$<TARGET_FILE:project_01_infantry_aim>" "-DEXPECTED=published=0"
      "-DEXTRA_ARGS=--cut"
      -P "${PROJECT_SOURCE_DIR}/cmake/CheckTutorial.cmake")
    set_tests_properties(project_01_infantry_aim_cut PROPERTIES TIMEOUT 15 LABELS "tutorial;projects")
    add_test(NAME project_01_infantry_aim_no_record COMMAND "${CMAKE_COMMAND}"
      "-DPROGRAM=$<TARGET_FILE:project_01_infantry_aim>" "-DEXPECTED=record_n=0"
      "-DEXTRA_ARGS=--no-record"
      -P "${PROJECT_SOURCE_DIR}/cmake/CheckTutorial.cmake")
    set_tests_properties(project_01_infantry_aim_no_record PROPERTIES TIMEOUT 15 LABELS "tutorial;projects")
  endif()
  add_test(NAME project_02_energy_rune_large COMMAND "${CMAKE_COMMAND}"
    "-DPROGRAM=$<TARGET_FILE:project_02_energy_rune>" "-DEXPECTED=mode=large"
    "-DEXTRA_ARGS=--large"
    -P "${PROJECT_SOURCE_DIR}/cmake/CheckTutorial.cmake")
  set_tests_properties(project_02_energy_rune_large PROPERTIES TIMEOUT 15 LABELS "tutorial;projects")
  add_test(NAME project_03_radar_station_swap COMMAND "${CMAKE_COMMAND}"
    "-DPROGRAM=$<TARGET_FILE:project_03_radar_station>" "-DEXPECTED=mismatch"
    "-DEXTRA_ARGS=--swap"
    -P "${PROJECT_SOURCE_DIR}/cmake/CheckTutorial.cmake")
  set_tests_properties(project_03_radar_station_swap PROPERTIES TIMEOUT 15 LABELS "tutorial;projects")
  add_test(NAME project_03_radar_station_drop COMMAND "${CMAKE_COMMAND}"
    "-DPROGRAM=$<TARGET_FILE:project_03_radar_station>" "-DEXPECTED=mismatch"
    "-DEXTRA_ARGS=--drop"
    -P "${PROJECT_SOURCE_DIR}/cmake/CheckTutorial.cmake")
  set_tests_properties(project_03_radar_station_drop PROPERTIES TIMEOUT 15 LABELS "tutorial;projects")
  add_test(NAME project_03_radar_station_isolate COMMAND "${CMAKE_COMMAND}"
    "-DPROGRAM=$<TARGET_FILE:project_03_radar_station>" "-DEXPECTED=first="
    "-DEXTRA_ARGS=--isolate"
    -P "${PROJECT_SOURCE_DIR}/cmake/CheckTutorial.cmake")
  set_tests_properties(project_03_radar_station_isolate PROPERTIES TIMEOUT 15 LABELS "tutorial;projects")
  add_test(NAME project_04_gimbal_chassis_slow COMMAND "${CMAKE_COMMAND}"
    "-DPROGRAM=$<TARGET_FILE:project_04_gimbal_chassis>" "-DEXPECTED=gimbal="
    "-DEXTRA_ARGS=--slow"
    -P "${PROJECT_SOURCE_DIR}/cmake/CheckTutorial.cmake")
  set_tests_properties(project_04_gimbal_chassis_slow PROPERTIES TIMEOUT 15 LABELS "tutorial;projects")
  if(TARGET project_05_referee_station)
    add_test(NAME project_05_referee_station_isolate COMMAND "${CMAKE_COMMAND}"
      "-DPROGRAM=$<TARGET_FILE:project_05_referee_station>" "-DEXPECTED=first="
      "-DEXTRA_ARGS=--isolate"
      -P "${PROJECT_SOURCE_DIR}/cmake/CheckTutorial.cmake")
    set_tests_properties(project_05_referee_station_isolate PROPERTIES TIMEOUT 15 LABELS "tutorial;projects")
  endif()
endif()
