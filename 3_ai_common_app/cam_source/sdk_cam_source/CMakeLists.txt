# cam_source/sdk_cam_source/CMakeLists.txt
# 收集源文件
set(SDK_CAM_SOURCE_SRC
    # sdk_cam_source
    ${CMAKE_CURRENT_SOURCE_DIR}/sdk_cam_source.cpp
)

# 构建摄像头源静态库
add_library(sdk_cam_source_lib STATIC ${SDK_CAM_SOURCE_SRC})

set(SCEPTER_INCLUDE_ROOT          ${CMAKE_CURRENT_SOURCE_DIR}/ScepterSDK_Lite/AArch64/Include)
if(CMAKE_SYSTEM_PROCESSOR STREQUAL 1126B)
    message(STATUS "====================== Configure Scepter SDK in CMAKE_SYSTEM_PROCESSOR:${CMAKE_SYSTEM_PROCESSOR}======================")
    set(SCEPTER_LIB_ROOT           ${CMAKE_CURRENT_SOURCE_DIR}/ScepterSDK_Lite/AArch64/Lib)
    set(SCEPTER_LIB_DIR             ${SCEPTER_LIB_ROOT} )
    set(SCEPTER_DRIVERS_LIB_DIR     ${SCEPTER_LIB_ROOT}/Drivers )

    # 关键1：指定库目录
    link_directories(
        ${SCEPTER_LIB_DIR}
        ${SCEPTER_DRIVERS_LIB_DIR}
    )
    # 关键2：改用-l库名
    set(SCEPTER_LIBS
        DSImgPreProcess  # 对应 libDSImgPreProcess.so
        Scepter_api      # 对应 libScepter_api.so
        colordriver      # 对应 libcolordriver.so
        tofdriver
        pthread dl m rt
    )

    # # 2. 定义 SO 文件的实际路径列表（而非库名）
    # file(GLOB SCEPTER_SO_FILES  # 新变量：存储so文件完整路径
    #     ${SCEPTER_LIB_DIR}/libDSImgPreProcess.so
    #     ${SCEPTER_LIB_DIR}/libScepter_api.so*
    #     ${SCEPTER_DRIVERS_LIB_DIR}/libcolordriver.so
    #     ${SCEPTER_DRIVERS_LIB_DIR}/libtofdriver.so
    # )

    # 3. 关键1：为静态库添加「接口级链接目录」（传递给最终可执行文件）
    # 作用：链接此静态库时，自动搜索这些目录，解决ld: cannot find -lxxx
    target_link_directories(sdk_cam_source_lib
        INTERFACE  # 接口级：传递给依赖此库的目标
        ${SCEPTER_LIB_DIR}
        ${SCEPTER_DRIVERS_LIB_DIR}
    )
else()
    message(STATUS "====================== Not Found ScepterSDK depends on CMAKE_SYSTEM_PROCESSOR:${CMAKE_SYSTEM_PROCESSOR}======================")
endif()

# 头文件包含
target_include_directories(sdk_cam_source_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/../
    ${CMAKE_CURRENT_SOURCE_DIR}/
    ${SCEPTER_INCLUDE_ROOT}
)

message(STATUS "====================== SCEPTER_LIBS:${SCEPTER_LIBS}======================")

# 链接依赖
target_link_libraries(sdk_cam_source_lib
    PRIVATE  # 仅静态库自身依赖，避免重复传递
    ${SCEPTER_LIBS}
    general_lib
    pthread
    m
)

# if(SCEPTER_SO_FILES AND EXISTS ${SCEPTER_SO_FILES})
#     install(FILES ${SCEPTER_SO_FILES}/ 
#         DESTINATION lib 
#         COMPONENT runtime
#     )
# else()
#     message(STATUS "SCEPTER_SO_FILES is empty or does not exist, skipping installation")
# endif()

if(SCEPTER_LIB_ROOT AND EXISTS ${SCEPTER_LIB_ROOT})
    install(DIRECTORY ${SCEPTER_LIB_ROOT}/ 
        DESTINATION lib 
        COMPONENT runtime
    )
else()
    message(STATUS "SCEPTER_LIB_ROOT is empty or does not exist, skipping installation")
endif()
