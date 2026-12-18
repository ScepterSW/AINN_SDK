# cam_source/CMakeLists.txt

add_library(protocol_lib INTERFACE )

add_subdirectory(radiance_protocol)

target_include_directories(protocol_lib INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/
)

target_link_libraries(protocol_lib INTERFACE
    radiance_protocol_lib
    general_lib
    pthread
    m
)
