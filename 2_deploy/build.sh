#!/bin/bash

set -e

. ./build.conf

# Verify camera type
SUPPORT_CAMERA_TYPES=("ds63" "nyx320" "ds62" "nyx310")
support_camera=0
for type in "${SUPPORT_CAMERA_TYPES[@]}"; do
  if [[ "${CAMERA_TYPE}" = "${type}" ]]; then
    support_camera=1
    break
  fi
done

if ((${support_camera} != 1)); then
  echo "${CAMERA_TYPE}" is invalid, current support camera types:"${SUPPORT_CAMERA_TYPES[@]}"
  exit -1
fi

# Verify model type
SUPPORT_MODEL_TYPES=("yolov5" "yolov8" "vzense_box")
support_model=0
for type in "${SUPPORT_MODEL_TYPES[@]}"; do
  if [[ "${MODEL_TYPE}" = "${type}" ]]; then 
    support_model=1
    break
  fi
done

if ((${support_model} != 1)); then
  echo "${MODEL_TYPE}" is invalid, current support model types:"${SUPPORT_MODEL_TYPES[@]}"
  exit -1
fi

if [[ -z ${CROSS_COMPILER_PATH} ]];then
  echo "Please set CROSS_COMPILER_PATH"
  echo "such as CROSS_COMPILER_PATH=/cross_compiler_toolchain/gcc-arm-13.0-2025.09-x86_64-aarch64-none-linux-gnu"
  exit -1
else
  # for rv1126 armhf
#   GCC_COMPILER=${CROSS_COMPILER_PATH}/bin/arm-linux-gnueabihf
  GCC_COMPILER=${CROSS_COMPILER_PATH}/bin/aarch64-buildroot-linux-gnu
fi

if [ -z ${CAMERA_TYPE} ]; then
  echo "Please set CAMERA_TYPE"
  echo "such as CAMERA_TYPE=ds63/nyx320/ds62/nyx310"
  exit -1
fi

if [ -z ${MODEL_TYPE} ]; then
  echo "Please set MODEL_TYPE"
  echo "such as MODEL_TYPE=yolov5/yolov8/vzense_box"
  exit -1
fi

# Debug / Release
if [[ -z ${BUILD_TYPE} ]];then
    BUILD_TYPE=Release
fi

ROOT_PWD=$( cd "$( dirname $0 )" && cd -P "$( dirname "$SOURCE" )" && pwd )
INSTALL_DIR=${ROOT_PWD}/install
BUILD_DIR=${ROOT_PWD}/build

if [ ! -d "${BUILD_DIR}" ];then
  mkdir ${BUILD_DIR}
fi

if [[ -d "${INSTALL_DIR}" ]]; then
  rm -rf ${INSTALL_DIR}
fi

echo "==================================="
echo "GCC_COMPILER=${GCC_COMPILER}"
echo "CAMERA_TYPE=${CAMERA_TYPE}"
echo "MODEL_TYPE=${MODEL_TYPE}"
echo "BUILD_TYPE=${BUILD_TYPE}"
echo "INSTALL_DIR=${INSTALL_DIR}"
echo "BUILD_DIR=${BUILD_DIR}"
echo "==================================="

cd  ${BUILD_DIR}
pwd
cmake \
    -DMODEL_TYPE=${MODEL_TYPE} \
    -DCMAKE_C_COMPILER=${GCC_COMPILER}-gcc \
    -DCMAKE_CXX_COMPILER=${GCC_COMPILER}-g++ \
    -DCMAKE_BUILD_TYPE=${BUILD_TYPE} \
    -DCMAKE_INSTALL_PREFIX=${INSTALL_DIR} ..

if [ $BUILD_ALGLIB -eq 1 ]; then
  cd ${BUILD_DIR}/algLib
  make -j8
  make install
  cd ${BUILD_DIR}
fi

if [ $BUILD_LIBTEST -eq 1 ]; then
  cd ${BUILD_DIR}/algLib_test_example
  make -j8
  make install
  cd ${BUILD_DIR}
fi

MODEL_DIRECTORY="${INSTALL_DIR}/model"
if [ ! -d "${MODEL_DIRECTORY}" ];then
  mkdir "${MODEL_DIRECTORY}"
fi

cp ${ROOT_PWD}/${MODEL_FILE_PATH} "${MODEL_DIRECTORY}/test.rknn"
cp -r ${ROOT_PWD}/bin ${INSTALL_DIR}
cp -r ${ROOT_PWD}/${TEST_IMAGES_PATH} ${INSTALL_DIR}

cd ${INSTALL_DIR}
tar -cvf ainn_boxDetection_Ver26_8_1_${CAMERA_TYPE}.tar  --transform="s,^,${CAMERA_TYPE}/ai_common_app_install/," *
mv *.tar ${INSTALL_DIR}/..