# algorithms/CMakeLists.txt
# 收集源文件
set(ALGORITHMS_SRC
    ${CMAKE_CURRENT_SOURCE_DIR}/algo_wrapper.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/algo_dummy_api.cpp
)

# 构建算法静态库
add_library(algorithms_lib STATIC ${ALGORITHMS_SRC})

# 头文件包含
target_include_directories(algorithms_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/          # algorithms根目录
)

message(STATUS "====================== Process the switch for CMAKE_SYSTEM_PROCESSOR:${CMAKE_SYSTEM_PROCESSOR} in algorithm ======================")
if(CMAKE_SYSTEM_PROCESSOR STREQUAL 1126B)
    message(STATUS "====================== Process the dependence for CMAKE_SYSTEM_PROCESSOR:${CMAKE_SYSTEM_PROCESSOR}======================")
    set(ALGORITHM_ROOT              ${CMAKE_CURRENT_SOURCE_DIR}/RV1126B)
    set(ALGORITHM_LIB_DIR           ${ALGORITHM_ROOT}/lib )
    set(ALGORITHM_CONFIG_DIR        ${ALGORITHM_ROOT}/config )
    set(ALGORITHM_MODEL_DIR         ${ALGORITHM_ROOT}/model )

    # 关键1：指定库目录
    link_directories(
        ${ALGORITHM_LIB_DIR}
    )
    # 关键2：改用-l库名
    set(ALGORITHM_LIBS
        alg #libalg.so
        pthread dl m rt
    )

    # 3. 关键1：为静态库添加「接口级链接目录」（传递给最终可执行文件）
    # 作用：链接此静态库时，自动搜索这些目录，解决ld: cannot find -lxxx
    target_link_directories(algorithms_lib
        INTERFACE  # 接口级：传递给依赖此库的目标
        ${ALGORITHM_LIB_DIR}
    )

else()
    message(STATUS "====================== Not Found OPENCV_LIB_ROOT depends on CMAKE_SYSTEM_PROCESSOR:${CMAKE_SYSTEM_PROCESSOR}======================")
endif()

# 链接依赖（算法可能依赖OpenCV和通用库）
target_link_libraries(algorithms_lib
    cam_source_lib
    general_lib  # 依赖log/json等
    ${ALGORITHM_LIBS}
)

if(ALGORITHM_LIB_DIR AND EXISTS ${ALGORITHM_LIB_DIR})
    install(DIRECTORY ${ALGORITHM_LIB_DIR}/ 
            DESTINATION lib 
            COMPONENT runtime
    )
else()
    message(STATUS "ALGORITHM_LIB_DIR is empty or does not exist, skipping installation")
endif()

if(ALGORITHM_CONFIG_DIR AND EXISTS ${ALGORITHM_CONFIG_DIR})
    install(DIRECTORY ${ALGORITHM_CONFIG_DIR}/ 
            DESTINATION config 
            COMPONENT runtime
    )
else()
    message(STATUS "ALGORITHM_CONFIG_DIR is empty or does not exist, skipping installation")
endif()

if(ALGORITHM_MODEL_DIR AND EXISTS ${ALGORITHM_MODEL_DIR})
    install(DIRECTORY ${ALGORITHM_MODEL_DIR}/ 
            DESTINATION model 
            COMPONENT runtime
    )
else()
    message(STATUS "ALGORITHM_MODEL_DIR is empty or does not exist, skipping installation")
endif()


