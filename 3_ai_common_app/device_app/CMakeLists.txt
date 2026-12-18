# device_app/CMakeLists.txt
# 收集各子模块源文件（手动列文件，避免GLOB的坑）
set(DEVICE_APP_SRC
    ${CMAKE_CURRENT_SOURCE_DIR}/device_bridge.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/device_config.cpp
    
)

# 构建通用静态库
add_library(device_app_lib STATIC ${DEVICE_APP_SRC})

# 头文件包含（PUBLIC：传递给链接该库的目标）
target_include_directories(device_app_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/          # 根目录
)

# 链接依赖（可能需要pthread/rt）
target_link_libraries(device_app_lib
    cam_source_lib
    algorithms_lib
    communication_lib
    protocol_lib
    general_lib
    pthread
    rt
    m
)