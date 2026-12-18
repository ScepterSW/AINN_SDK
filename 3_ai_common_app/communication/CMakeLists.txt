# cam_source/CMakeLists.txt

add_library(communication_lib INTERFACE )

add_subdirectory(socket_com)

target_include_directories(communication_lib INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/
)

target_link_libraries(communication_lib INTERFACE
    socket_com_lib
    general_lib
    pthread
    m
)