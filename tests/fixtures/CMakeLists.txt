# 历史集成测试的私有装配。仅测试目标使用，避免教程迭代改变回归用例的输入。
function(tact_test_fixture name dependency)
  file(GLOB sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/${name}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/${name}/module/*.cpp")
  add_library(${name}_lib STATIC ${sources})
  target_include_directories(${name}_lib PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/${name}")
  target_link_libraries(${name}_lib PUBLIC ${dependency})
endfunction()

foreach(name IN ITEMS min_app port_line fanout_app continue_app router_app device_app server_app)
  tact_test_fixture(${name} tact::tact)
endforeach()
if(TARGET tact::yaml)
  tact_test_fixture(param_app tact::yaml)
endif()
add_library(full_app_headers INTERFACE)
target_include_directories(full_app_headers INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/full_app")
target_link_libraries(full_app_headers INTERFACE tact::tact)
