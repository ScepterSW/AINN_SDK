# communication/socket_com/CMakeLists.txt
# 收集源文件
set(SOCKET_COM_SRC
    ${CMAKE_CURRENT_SOURCE_DIR}/socket_com.cpp
)

add_library(socket_com_lib STATIC ${SOCKET_COM_SRC})

# 头文件包含
target_include_directories(socket_com_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/
    ${CMAKE_CURRENT_SOURCE_DIR}/../
)

# 链接依赖
target_link_libraries(socket_com_lib
    general_lib  # 依赖log/misc/v4l2等
    pthread
    m
)
