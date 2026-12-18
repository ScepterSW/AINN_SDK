# general/platform/CMakeLists.txt
# 收集各子模块源文件（手动列文件，避免GLOB的坑）
set(GENERAL_PLATFORM_SRC
    ${CMAKE_CURRENT_SOURCE_DIR}/uart/uart_com.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/signal_handler/seg_fault_handler.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/signal_handler/sig_handler.cpp

)

set(OPENCV_INCLUDE_ROOT             ${CMAKE_CURRENT_SOURCE_DIR}/opencv/include/opencv4)
set(TURBOJPEG_INCLUDE_ROOT          ${CMAKE_CURRENT_SOURCE_DIR}/opencv/include/turbojpeg)

if(CMAKE_SYSTEM_PROCESSOR STREQUAL 1126B)
    set(OPENCV_LIB_ROOT           ${CMAKE_CURRENT_SOURCE_DIR}/opencv/lib1126B)

    set(OPENCV_LIB_DIR            ${OPENCV_LIB_ROOT})
    set(OPENCV_3RDPARTY_LIB_DIR   ${OPENCV_LIB_ROOT}/opencv4/3rdparty)
    set(OPENCV_LIBS
        ${OPENCV_LIB_DIR}/libopencv_world.a
        ${OPENCV_3RDPARTY_LIB_DIR}/libade.a
        # ${OPENCV_3RDPARTY_LIB_DIR}/liblibjpeg-turbo.a
        ${OPENCV_3RDPARTY_LIB_DIR}/liblibopenjp2.a
        ${OPENCV_3RDPARTY_LIB_DIR}/liblibpng.a
        ${OPENCV_3RDPARTY_LIB_DIR}/liblibprotobuf.a
        ${OPENCV_3RDPARTY_LIB_DIR}/liblibtiff.a
        ${OPENCV_3RDPARTY_LIB_DIR}/liblibwebp.a
        ${OPENCV_3RDPARTY_LIB_DIR}/libquirc.a
        ${OPENCV_3RDPARTY_LIB_DIR}/libzlib.a
        ${OPENCV_3RDPARTY_LIB_DIR}/libturbojpeg.a
        pthread dl m rt
    )
elseif(CMAKE_SYSTEM_PROCESSOR STREQUAL Ubuntu)
    set(OPENCV_LIB_ROOT           ${CMAKE_CURRENT_SOURCE_DIR}/opencv/libUbuntu)

    set(OPENCV_LIB_DIR            ${OPENCV_LIB_ROOT})
    set(OPENCV_3RDPARTY_LIB_DIR   ${OPENCV_LIB_ROOT}/opencv4/3rdparty)
    set(OPENCV_LIBS
        ${OPENCV_LIB_DIR}/libopencv_world.a
        ${OPENCV_3RDPARTY_LIB_DIR}/libade.a
        ${OPENCV_3RDPARTY_LIB_DIR}/liblibjpeg-turbo.a
        ${OPENCV_3RDPARTY_LIB_DIR}/liblibopenjp2.a
        ${OPENCV_3RDPARTY_LIB_DIR}/liblibpng.a
        ${OPENCV_3RDPARTY_LIB_DIR}/liblibprotobuf.a
        ${OPENCV_3RDPARTY_LIB_DIR}/liblibtiff.a
        ${OPENCV_3RDPARTY_LIB_DIR}/liblibwebp.a
        ${OPENCV_3RDPARTY_LIB_DIR}/libquirc.a
        pthread dl m rt z
    )
else()
    message(STATUS "====================== Not Found OPENCV_LIB_ROOT depends on CMAKE_SYSTEM_PROCESSOR:${CMAKE_SYSTEM_PROCESSOR}======================")
endif()

message(STATUS "====================== OPENCV_LIB_DIR:${OPENCV_LIB_DIR}======================")
message(STATUS "====================== OPENCV_LIBS: ${OPENCV_LIBS} ======================")


# 构建通用静态库
add_library(general_platform_lib STATIC ${GENERAL_PLATFORM_SRC})

# 头文件包含（PUBLIC：传递给链接该库的目标）
target_include_directories(general_platform_lib PUBLIC
    ${OPENCV_INCLUDE_ROOT}          # OPENCV根目录
    ${TURBOJPEG_INCLUDE_ROOT}

    ${CMAKE_CURRENT_SOURCE_DIR}/
    ${CMAKE_CURRENT_SOURCE_DIR}/uart
    ${CMAKE_CURRENT_SOURCE_DIR}/signal_handler
)

# 链接依赖（log/misc可能需要pthread/rt）
target_link_libraries(general_platform_lib
    ${OPENCV_LIBS}
    general_lib
    pthread
    rt
    m
)