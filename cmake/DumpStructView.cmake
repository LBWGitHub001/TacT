# 编译时把各示例的 struct_for_view 画成结构图，默认打开。
#
# CMake configure 只登记目标，不跑 dump、不调 Python、不调 dot。
# 图在编译 dump 可执行文件之后的 POST_BUILD 写出：
# ${CMAKE_BINARY_DIR}/struct/<name>.json，以及 .png 与 .pdf（无 Graphviz 则 .dot）。
# 调用：tact_add_struct_view(<name> <link_target> <namespace>)

find_package(Python3 COMPONENTS Interpreter)
find_program(TACT_GRAPHVIZ_DOT NAMES dot)

set(_TACT_DUMP_STRUCT_CPP "${CMAKE_CURRENT_LIST_DIR}/../tact/tools/dump_struct.cpp")
set(_TACT_VIEW_STRUCT_PY "${CMAKE_CURRENT_LIST_DIR}/../tact/tools/view_struct.py")

if(TACT_VIEW_STRUCT)
  if(NOT Python3_Interpreter_FOUND)
    message(WARNING "TACT_VIEW_STRUCT 需要 Python3，已跳过结构图")
  else()
    if(NOT TARGET struct_view)
      add_custom_target(
        struct_view ALL
        COMMENT "示例结构图在 ${CMAKE_BINARY_DIR}/struct")
    endif()
    if(TACT_GRAPHVIZ_DOT)
      message(STATUS "结构图格式: png、pdf（找到 ${TACT_GRAPHVIZ_DOT}）")
    else()
      message(STATUS "未找到 Graphviz dot，结构图只写 DOT")
    endif()
  endif()
endif()

# 为示例生成 dump 可执行文件，并在编译该目标后写出结构图。
#
# @param name 产物前缀，如 min_app
# @param link_target 链接目标（静态库或 INTERFACE）
# @param ns 示例命名空间，如 min_app
# @param ARGN 可选 `TOPOLOGY_ONLY`，仅调用 `init_topology()` 而不触发硬件 `init()`
function(tact_add_struct_view name link_target ns)
  if(NOT TACT_VIEW_STRUCT)
    return()
  endif()
  if(NOT Python3_Interpreter_FOUND)
    return()
  endif()
  if(NOT TARGET struct_view)
    return()
  endif()

  set(_dump "${name}_dump_struct")
  add_executable(${_dump} EXCLUDE_FROM_ALL "${_TACT_DUMP_STRUCT_CPP}")
  target_link_libraries(${_dump} PRIVATE ${link_target})
  target_compile_definitions(${_dump} PRIVATE TACT_DUMP_NS=${ns})
  list(FIND ARGN "TOPOLOGY_ONLY" _topo_idx)
  if(NOT _topo_idx EQUAL -1)
    target_compile_definitions(${_dump} PRIVATE TACT_DUMP_TOPOLOGY_ONLY=1)
  endif()
  set_property(
    TARGET ${_dump}
    APPEND
    PROPERTY LINK_DEPENDS "${_TACT_VIEW_STRUCT_PY}")

  set(_struct_dir "${CMAKE_BINARY_DIR}/struct")
  set(_json "${_struct_dir}/${name}.json")
  if(TACT_GRAPHVIZ_DOT)
    set(_png "${_struct_dir}/${name}.png")
    set(_pdf "${_struct_dir}/${name}.pdf")
    add_custom_command(
      TARGET ${_dump}
      POST_BUILD
      COMMAND "${CMAKE_COMMAND}" -E make_directory "${_struct_dir}"
      COMMAND "$<TARGET_FILE:${_dump}>" "${_json}"
      COMMAND
        "${Python3_EXECUTABLE}"
        "${_TACT_VIEW_STRUCT_PY}"
        "${_json}"
        --format png
        -o "${_png}"
      COMMAND
        "${Python3_EXECUTABLE}"
        "${_TACT_VIEW_STRUCT_PY}"
        "${_json}"
        --format pdf
        -o "${_pdf}"
      COMMENT "写出 ${name} 结构图（png、pdf）"
      VERBATIM)
  else()
    set(_dot "${_struct_dir}/${name}.dot")
    add_custom_command(
      TARGET ${_dump}
      POST_BUILD
      COMMAND "${CMAKE_COMMAND}" -E make_directory "${_struct_dir}"
      COMMAND "$<TARGET_FILE:${_dump}>" "${_json}"
      COMMAND
        "${Python3_EXECUTABLE}"
        "${_TACT_VIEW_STRUCT_PY}"
        "${_json}"
        --format dot
        -o "${_dot}"
      COMMENT "写出 ${name} 结构图（dot）"
      VERBATIM)
  endif()

  add_dependencies(struct_view ${_dump})
  if(TARGET ${name})
    add_dependencies(${name} ${_dump})
  endif()
endfunction()
