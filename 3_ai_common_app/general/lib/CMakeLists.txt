# general/lib/CMakeLists.txt
# 收集各子模块源文件（手动列文件，避免GLOB的坑）
set(GENERAL_LIB_SRC
    # file模块
    ${CMAKE_CURRENT_SOURCE_DIR}/file/file_common_op.cpp
    # json模块
    ${CMAKE_CURRENT_SOURCE_DIR}/json/json_format.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/json/json_reader.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/json/json_value.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/json/json_writer.cpp
    # log模块
    ${CMAKE_CURRENT_SOURCE_DIR}/log/log_engine.cpp
    # misc模块
    ${CMAKE_CURRENT_SOURCE_DIR}/misc/misc_func.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/misc/startup_args.cpp
    # ${CMAKE_CURRENT_SOURCE_DIR}/misc/v4l2_tool.cpp
    # version模块
    ${CMAKE_CURRENT_SOURCE_DIR}/version/version.cpp
)

# 构建通用静态库
add_library(general_lib STATIC ${GENERAL_LIB_SRC})

# 头文件包含（PUBLIC：传递给链接该库的目标）
target_include_directories(general_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/          # lib根目录
    ${CMAKE_CURRENT_SOURCE_DIR}/condition_variable
    ${CMAKE_CURRENT_SOURCE_DIR}/file
    ${CMAKE_CURRENT_SOURCE_DIR}/json
    ${CMAKE_CURRENT_SOURCE_DIR}/lock
    ${CMAKE_CURRENT_SOURCE_DIR}/log
    ${CMAKE_CURRENT_SOURCE_DIR}/misc
    ${CMAKE_CURRENT_SOURCE_DIR}/queue
    ${CMAKE_CURRENT_SOURCE_DIR}/version
)

# 链接依赖（log/misc可能需要pthread/rt）
target_link_libraries(general_lib
    pthread
    rt
    m
)