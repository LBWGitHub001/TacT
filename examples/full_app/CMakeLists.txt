add_executable(full_app main.cpp)
target_include_directories(full_app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(full_app PRIVATE auto_aim::frame)
