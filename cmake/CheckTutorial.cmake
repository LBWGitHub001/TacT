# 两项都要满足。CTest 的 PASS_REGULAR_EXPRESSION 会忽略非零退出码。
if(NOT DEFINED EXTRA_ARGS)
  set(EXTRA_ARGS)
endif()
execute_process(COMMAND "${PROGRAM}" --fast ${EXTRA_ARGS} RESULT_VARIABLE status OUTPUT_VARIABLE output
                ERROR_VARIABLE errors TIMEOUT 8 OUTPUT_STRIP_TRAILING_WHITESPACE)
string(FIND "${output}" "${EXPECTED}" position)
if(NOT "${status}" STREQUAL "0" OR position EQUAL -1)
  message(FATAL_ERROR "${PROGRAM} 退出状态 ${status}，预期包含 ${EXPECTED}\n${output}\n${errors}")
endif()
