# 独立小工程编译一次源文件，必须失败，且诊断匹配 NEEDLE。
if(NOT DEFINED SOURCE_FILE OR NOT DEFINED INCLUDE_DIR OR NOT DEFINED WORKDIR OR NOT DEFINED NEEDLE)
  message(FATAL_ERROR "ExpectCompileFail: SOURCE_FILE, INCLUDE_DIR, WORKDIR, NEEDLE required")
endif()

file(REMOVE_RECURSE "${WORKDIR}")
file(MAKE_DIRECTORY "${WORKDIR}")
file(WRITE "${WORKDIR}/CMakeLists.txt"
  "cmake_minimum_required(VERSION 3.16)\n"
  "project(compile_fail LANGUAGES CXX)\n"
  "add_executable(t \"${SOURCE_FILE}\")\n"
  "target_include_directories(t PRIVATE \"${INCLUDE_DIR}\")\n"
  "target_compile_features(t PRIVATE cxx_std_17)\n")

set(_cfg_args -S "${WORKDIR}" -B "${WORKDIR}/build")
if(DEFINED GENERATOR AND NOT GENERATOR STREQUAL "")
  list(APPEND _cfg_args -G "${GENERATOR}")
endif()
if(DEFINED MAKE_PROGRAM AND NOT MAKE_PROGRAM STREQUAL "")
  list(APPEND _cfg_args "-DCMAKE_MAKE_PROGRAM=${MAKE_PROGRAM}")
endif()
if(DEFINED CXX_COMPILER AND NOT CXX_COMPILER STREQUAL "")
  list(APPEND _cfg_args "-DCMAKE_CXX_COMPILER=${CXX_COMPILER}")
endif()

execute_process(
  COMMAND "${CMAKE_COMMAND}" ${_cfg_args}
  RESULT_VARIABLE _cfg_result
  OUTPUT_VARIABLE _cfg_out
  ERROR_VARIABLE _cfg_err)
if(NOT _cfg_result EQUAL 0)
  message(FATAL_ERROR "compile_fail configure failed:\n${_cfg_out}\n${_cfg_err}")
endif()

execute_process(
  COMMAND "${CMAKE_COMMAND}" --build "${WORKDIR}/build"
  RESULT_VARIABLE _build_result
  OUTPUT_VARIABLE _build_out
  ERROR_VARIABLE _build_err)

set(_log "${_build_out}\n${_build_err}")
if(_build_result EQUAL 0)
  message(FATAL_ERROR "compile_fail unexpectedly compiled:\n${_log}")
endif()
if(NOT _log MATCHES "${NEEDLE}")
  message(FATAL_ERROR "compile_fail failed for the wrong reason (need '${NEEDLE}'):\n${_log}")
endif()
