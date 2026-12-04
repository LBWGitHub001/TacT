# 构建时把各示例的 struct_for_view 画成结构图，默认打开。
#
# 产物在 ${CMAKE_BINARY_DIR}/struct/<name>.json，以及 .png 与 .pdf（无 Graphviz 则 .dot）。
# 调用：auto_aim_add_struct_view(<name> <link_target> <namespace>)

find_package(Python3 COMPONENTS Interpreter)
find_program(AUTO_AIM_GRAPHVIZ_DOT NAMES dot)

if(AUTO_AIM_VIEW_STRUCT AND AUTO_AIM_BUILD_EXAMPLES)
  if(NOT Python3_Interpreter_FOUND)
    message(WARNING "AUTO_AIM_VIEW_STRUCT 需要 Python3，已跳过结构图")
  else()
    if(NOT TARGET struct_view)
      add_custom_target(
        struct_view ALL
        COMMENT "示例结构图在 ${CMAKE_BINARY_DIR}/struct")
    endif()
    if(AUTO_AIM_GRAPHVIZ_DOT)
      message(STATUS "结构图格式: png、pdf（找到 ${AUTO_AIM_GRAPHVIZ_DOT}）")
    else()
      message(STATUS "未找到 Graphviz dot，结构图只写 DOT")
    endif()
  endif()
endif()

# 为示例生成 dump 可执行文件，并在默认构建里写出结构图。
#
# @param name 产物前缀，如 min_app
# @param link_target 链接目标（静态库或 INTERFACE）
# @param ns 示例命名空间，如 min_app
function(auto_aim_add_struct_view name link_target ns)
  if(NOT AUTO_AIM_VIEW_STRUCT OR NOT AUTO_AIM_BUILD_EXAMPLES)
    return()
  endif()
  if(NOT Python3_Interpreter_FOUND)
    return()
  endif()
  if(NOT TARGET struct_view)
    return()
  endif()

  set(AUTO_AIM_DUMP_NS ${ns})
  set(_gen_cpp "${CMAKE_CURRENT_BINARY_DIR}/dump_struct.cpp")
  configure_file(
    "${PROJECT_SOURCE_DIR}/tools/dump_struct.cpp.in"
    "${_gen_cpp}"
    @ONLY)

  set(_dump "${name}_dump_struct")
  add_executable(${_dump} EXCLUDE_FROM_ALL "${_gen_cpp}")
  target_link_libraries(${_dump} PRIVATE ${link_target})

  set(_struct_dir "${CMAKE_BINARY_DIR}/struct")
  set(_json "${_struct_dir}/${name}.json")
  if(AUTO_AIM_GRAPHVIZ_DOT)
    set(_png "${_struct_dir}/${name}.png")
    set(_pdf "${_struct_dir}/${name}.pdf")
    set(_graphs "${_png}" "${_pdf}")
  else()
    set(_dot "${_struct_dir}/${name}.dot")
    set(_graphs "${_dot}")
  endif()

  if(AUTO_AIM_GRAPHVIZ_DOT)
    add_custom_command(
      OUTPUT ${_graphs}
      COMMAND "${CMAKE_COMMAND}" -E make_directory "${_struct_dir}"
      COMMAND "$<TARGET_FILE:${_dump}>" "${_json}"
      COMMAND
        "${Python3_EXECUTABLE}"
        "${PROJECT_SOURCE_DIR}/tools/view_struct.py"
        "${_json}"
        --format png
        -o "${_png}"
      COMMAND
        "${Python3_EXECUTABLE}"
        "${PROJECT_SOURCE_DIR}/tools/view_struct.py"
        "${_json}"
        --format pdf
        -o "${_pdf}"
      DEPENDS ${_dump} "${PROJECT_SOURCE_DIR}/tools/view_struct.py"
      BYPRODUCTS "${_json}"
      COMMENT "写出 ${name} 结构图（png、pdf）"
      VERBATIM)
  else()
    add_custom_command(
      OUTPUT ${_graphs}
      COMMAND "${CMAKE_COMMAND}" -E make_directory "${_struct_dir}"
      COMMAND "$<TARGET_FILE:${_dump}>" "${_json}"
      COMMAND
        "${Python3_EXECUTABLE}"
        "${PROJECT_SOURCE_DIR}/tools/view_struct.py"
        "${_json}"
        --format dot
        -o "${_dot}"
      DEPENDS ${_dump} "${PROJECT_SOURCE_DIR}/tools/view_struct.py"
      BYPRODUCTS "${_json}"
      COMMENT "写出 ${name} 结构图（dot）"
      VERBATIM)
  endif()

  add_custom_target(${name}_struct_view ALL DEPENDS ${_graphs})
  add_dependencies(struct_view ${name}_struct_view)
endfunction()
