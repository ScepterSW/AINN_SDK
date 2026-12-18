#!/bin/bash
set -e

# 支持的平台列表
SUPPORT_PLATFORMS=("1126B")
# 默认输出目录
BUILD_DIR="./build"

# 解析参数
if [ $# -eq 0 ]; then
    echo "Usage: $0 <platform> [clean]"
    echo "Supported platforms: ${SUPPORT_PLATFORMS[*]}"
    exit 1
fi
PLATFORM=$1
CLEAN=$2

# 检查平台合法性
if ! [[ " ${SUPPORT_PLATFORMS[@]} " =~ " ${PLATFORM} " ]]; then
    echo "Error: Unsupported platform '${PLATFORM}'"
    exit 1
fi

# 清理构建目录
if [ "$CLEAN" = "clean" ]; then
    rm -rf ${BUILD_DIR}/${PLATFORM}
    echo "Cleaned build dir for ${PLATFORM}"
    exit 0
fi

# 创建构建目录
mkdir -p ${BUILD_DIR}/${PLATFORM}
cd ${BUILD_DIR}/${PLATFORM}

# 选择cmake文件
TOOLCHAIN_FILE="build_configs/"$PLATFORM".cmake"

# 执行CMake + 编译
cmake -DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN_FILE} ../../
make -j$(nproc)
make install

echo "Build success!"
