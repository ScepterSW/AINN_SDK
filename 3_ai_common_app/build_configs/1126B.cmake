
# 指定目标系统
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR 1126B)

# 指定交叉工具链前缀
set(TOOLCHAIN_PREFIX "/cross_compiler_toolchain/gcc-arm-13.0-2025.09-x86_64-aarch64-none-linux-gnu/bin/aarch64-linux-")
set(CMAKE_C_COMPILER "${TOOLCHAIN_PREFIX}gcc")
set(CMAKE_CXX_COMPILER "${TOOLCHAIN_PREFIX}g++")
set(CMAKE_ASM_COMPILER "${TOOLCHAIN_PREFIX}gcc")
set(CMAKE_STRIP "${TOOLCHAIN_PREFIX}strip")

# 指定编译选项
set(CMAKE_C_FLAGS "-march=armv8-a" CACHE STRING "" FORCE)
set(CMAKE_CXX_FLAGS "-march=armv8-a" CACHE STRING "" FORCE)

# 平台宏定义（供代码层判断）
add_definitions(-DTARGET_SOC_1126B -DTARGET_PLATFORM_LINUX   -D__SCEPTER_SDK_CAMERA_SUPPORT__ -D__USE_DUMMY_ALGO_API__)

