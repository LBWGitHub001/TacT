foreach(mode IN ITEMS slow normal)
  set(args --fast)
  if(mode STREQUAL "slow")
    list(APPEND args --slow)
  endif()
  execute_process(COMMAND "${PROGRAM}" ${args} TIMEOUT 6 RESULT_VARIABLE status
                  ERROR_VARIABLE log OUTPUT_VARIABLE output)
  if(NOT "${status}" STREQUAL "0" OR
     (mode STREQUAL "slow" AND NOT log MATCHES "${WARNING}") OR
     (mode STREQUAL "normal" AND log MATCHES "${WARNING}"))
    message(FATAL_ERROR "${mode} ${WARNING} status=${status} ${output} ${log}")
  endif()
endforeach()
