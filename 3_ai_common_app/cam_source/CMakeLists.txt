# cam_source/CMakeLists.txt

add_library(cam_source_lib INTERFACE )

add_subdirectory(sdk_cam_source)

target_include_directories(cam_source_lib INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/
)

target_link_libraries(cam_source_lib INTERFACE
    sdk_cam_source_lib
    general_lib
    pthread
    m
)
