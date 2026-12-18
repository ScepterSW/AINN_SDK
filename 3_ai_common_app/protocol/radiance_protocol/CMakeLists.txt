# protocol/radiance_protocol/CMakeLists.txt
# 收集源文件
set(RADIANCE_PROTOCOL_SRC
    ${CMAKE_CURRENT_SOURCE_DIR}/radiance_protocol_handler.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/radiance_protocol.cpp
)

add_library(radiance_protocol_lib STATIC ${RADIANCE_PROTOCOL_SRC})

# 头文件包含
target_include_directories(radiance_protocol_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/
)

# 链接依赖
target_link_libraries(radiance_protocol_lib
    device_app_lib  
    algorithms_lib
    general_lib  # 依赖log/misc/v4l2等
    pthread
    m
)
