# CMakeLists.txt
cmake_minimum_required(VERSION 3.20)
project(ai_common_app C CXX)

# 设置通用编译选项
set(CMAKE_C_STANDARD   11)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_POSITION_INDEPENDENT_CODE ON) 

# ========== 核心：恢复并修正 RPATH 控制（必须开启） ==========
# 1. 禁用「自动将链接路径加入 RPATH」（阻止绝对路径追加）
set(CMAKE_INSTALL_RPATH_USE_LINK_PATH OFF)
set(CMAKE_BUILD_RPATH_USE_LINK_PATH OFF)
# 2. 启用 RPATH 基础开关（确保自定义 RPATH 生效）
set(CMAKE_SKIP_BUILD_RPATH OFF)       # 编译阶段保留 RPATH
set(CMAKE_SKIP_INSTALL_RPATH OFF)     # 安装阶段保留 RPATH
set(CMAKE_BUILD_RPATH_USE_ORIGIN ON)  # 启用 $ORIGIN 解析

set(CMAKE_BUILD_TYPE Release)
#set(CMAKE_BUILD_TYPE Debug)

if(CMAKE_BUILD_TYPE STREQUAL Debug)
    add_definitions(-DDEBUG)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -g -O0 -Wno-deprecated-declarations -Wno-deprecated-enum-enum-conversion")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g -O0 -Wno-deprecated-declarations -Wno-deprecated-enum-enum-conversion")
else()
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O2 -Wall -Wno-deprecated-declarations -Wno-deprecated-enum-enum-conversion")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O2 -Wall -Wno-deprecated-declarations -Wno-deprecated-enum-enum-conversion")
endif()

message(STATUS "====================== Found CMAKE_SYSTEM_PROCESSOR: ${CMAKE_SYSTEM_PROCESSOR}, CMAKE_SYSTEM_NAME : ${CMAKE_SYSTEM_NAME} ======================")
message(STATUS "==================== CMAKE_C_FLAGS   : ${CMAKE_C_FLAGS} ====================")
message(STATUS "==================== CMAKE_CXX_FLAGS : ${CMAKE_CXX_FLAGS} ====================")


add_subdirectory(general/lib)          # json/log/file
add_subdirectory(general/platform)     # json/log/file
add_subdirectory(communication)        # tcp
add_subdirectory(protocol)             # protocol
add_subdirectory(cam_source)           # sdk/socket camera
add_subdirectory(algorithms)           # algorithms
add_subdirectory(device_app)           # device app

include_directories(
    ${CMAKE_SOURCE_DIR}/ 
    # target_include_directories(PUBLIC)
)

# # ===================== 最终可执行文件（入口：main.cpp） =====================
add_executable(${PROJECT_NAME} device_app/main.cpp)

# 关键：用 \\$ORIGIN 双层转义，彻底解决双 $ 问题
# CMake 解析 \\$ → \$，Shell 解析 \$ → $，链接器最终收到 $ORIGIN
set_target_properties(${PROJECT_NAME} PROPERTIES
    LINK_FLAGS "-Wl,--enable-new-dtags -Wl,--rpath=\\$ORIGIN:\\$ORIGIN/../lib:\\$ORIGIN/../lib/Drivers"
)


message(STATUS "==================== LINK_FLAGS : ${CMAKE_CXX_FLAGS} ====================")
# ===================== 链接所有模块库 + 系统库 =====================
target_link_libraries(${PROJECT_NAME}
    device_app_lib          # 设备应用层
    algorithms_lib          # 算法模块
    cam_source_lib          # 摄像头源模块
    communication_lib       # 通信模块
    protocol_lib            # 通信模块
    general_lib             # 通用工具库（json/log/file等）
    general_platform_lib    # 通用工具库（可能依赖平台）
    # 补充系统依赖
    pthread rt m dl
)

# 安装路径
set(CMAKE_INSTALL_PREFIX "${CMAKE_SOURCE_DIR}/ai_common_app_install" CACHE PATH "Install root directory" FORCE)
install(TARGETS ${PROJECT_NAME} DESTINATION bin)

# install(DIRECTORY ${CMAKE_SOURCE_DIR}/device_app/config_file/
#     DESTINATION etc/ai_common_app
#     FILES_MATCHING PATTERN "*.json"
# )

