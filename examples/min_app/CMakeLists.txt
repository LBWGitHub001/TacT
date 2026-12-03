add_executable(min_app main.cpp)
target_include_directories(min_app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(min_app PRIVATE auto_aim::frame)
