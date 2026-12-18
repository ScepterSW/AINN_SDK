# ai\_common\_app框架介绍

---

## **一、app的执行与数据输出方式：**

- TCP 网络输出（默认）
- UART485 串口输出（通过启动参数-m来选择485模式输出）./ai_common_app -m 

## 二、整体架构

### 2.1 目录结构总览

```
├── CMakeLists.txt          # 顶层构建脚本
├── build.sh                # 构建启动脚本
├── build_configs/          # 平台工具链配置
│   ├── 1126B.cmake
├── build/                  # 构建输出目录
├── device_app/             # 设备应用层（主入口）
│   ├── main.cpp
│   ├── device_bridge.h/cpp
│   └── device_config.h/cpp
├── algorithms/             # 算法模块层
│   ├── algo_api.h
│   ├── algo_define.h
│   ├── algo_wrapper.h/cpp
│   └── algo_dummy_api.cpp
├── cam_source/             # 相机源层
│   ├── cam_source.h
│   └── sdk_cam_source/
│       ├── sdk_cam_source.h/cpp
│       └── ScepterSDK_Lite 
├── communication/          # 通信传输层
│   ├── base_com.h
│   └── socket_com/
│       └── socket_com.h/cpp
├── protocol/               # 协议解析层
│   └── radiance_protocol/
│       ├── radiance_protocol.h/cpp
│       └── radiance_protocol_handler.h/cpp
└── general/                # 通用工具层
    ├── lib/
    │   ├── log/            # 日志系统
    │   ├── json/           # JSON 解析
    │   ├── queue/          # 环形队列
    │   ├── file/           # 文件操作
    │   ├── lock/           # 锁工具
    │   ├── misc/           # 杂项工具
    │   └── version/        # 版本信息
    └── platform/
        ├── opencv/         # OpenCV 库（多平台）
        ├── signal_handler/ # 信号处理
        └── uart/           # 串口通信
```



### 2\.2 架构分层

```
┌─────────────────────────────────────────────────┐
│              device_app（设备应用层、主入口）       │
│  main.cpp / device_bridge / device_config       │
├─────────────────────────────────────────────────┤
│              algorithms（算法模块层）            │
│  algo_wrapper / algo_api / algo_define          │
├─────────────────────────────────────────────────┤
│              cam_source（相机源层）              │
│  CameraSource 抽象基类 / SDKCameraSource        │
├─────────────────────────────────────────────────┤
│           communication（通信传输层）            │
│  BaseCom 抽象基类 / SocketTcpCom / UartCom      │
├─────────────────────────────────────────────────┤
│            protocol（协议解析层）                │
│  RadianceProtocol / RadianceProtocolHandler     │
├─────────────────────────────────────────────────┤
│            general（通用工具层）                 │
│  log / json / queue / file / lock / misc 等     │
└─────────────────────────────────────────────────┘
```

**5 个核心线程：**

|线程名|职责|关键操作|
|---|---|---|
|`Ai_cam_sdk`|相机帧采集|从 Scepter SDK 获取深度/IR/RGB 帧 → 推入相机帧队列|
|`AI_In`|算法输入|从相机队列取帧 → 格式转换 → 推送给算法库|
|`AI_Out`|算法库推理结果的获取|调用算法库处理帧 → 通过回调返回结果|
|`Ai_outdata`|结果输出|从结果队列取帧 → 协议编码 → TCP/UART 发送|
|`Ai_cmd`|命令处理|接收 TCP 命令 → 协议解析 → 执行控制 → 返回响应|

---

## 三、详细说明

### 3\.1 device\_app — 设备应用层

**目录：**`device_app/`

**核心文件：**

|文件|说明|
|---|---|
|`main.cpp`|程序主入口，初始化各模块、启动 5 个核心线程|
|`device_bridge.h/cpp`|设备桥接类，统一管理相机、算法、配置三大模块|
|`device_config.h/cpp`|设备配置管理，基于 JSON 配置文件的读写与持久化|

**关键类 — DeviceBridge：**

- 桥接模式设计，将相机源（CameraSource）、算法封装（AlgorithmWrapper）、设备配置（DeviceConfig）三者整合

- 提供 AI 相关的统一操作接口：启动/停止 AI、设置输入图像类型、切换工作模式等

**关键类 — DeviceConfig：**

- 基于 JSON 的配置文件管理
- 支持 AI 工作模式配置、输入数据类型开关、AI 状态持久化

**主函数 main\.cpp 初始化流程：**

1. 创建SDK、算法、配置、设备桥接对象实例
2. 初始化输入与输出队列
3. 启动相机采集线程（Ai\_cam_sdk）
4. 启动算法输入线程（AI_In）
5. algo_result_callback注册并启动算法结果回调线程（AI_Out）
6. 启动结果输出线程（Ai\_outdata）
7. 启动命令处理线程（Ai\_cmd）

---

### 3\.2 algorithms — 算法模块层

**目录：**`algorithms/`

**核心文件：**

|文件|说明|
|---|---|
|`algo_api.h`|算法 C 接口定义，标准化的算法库 API|
|`algo_define.h`|算法数据结构与枚举定义|
|`algo_wrapper.h/cpp`|算法 C\+\+ 封装类 AlgorithmWrapper|
|`algo_dummy_api.cpp`|Dummy 算法实现（调试/无算法库时使用）|
|`CMakeLists.txt`|算法模块构建配置，支持多平台算法库链接|

**算法 C 接口（algo\_api\.h）：**

标准的 6 个 C 函数接口，算法库以动态库（\.so）形式提供：

|函数|功能|
|---|---|
|`algo_initialize()`|初始化算法库，传入初始化参数和回调函数|
|`algo_ctrl_start()`|启动算法处理线程|
|`algo_ctrl_stop()`|停止算法处理线程|
|`algo_push_frame()`|向算法推送帧数据|
|`algo_set_param()`|设置算法参数|
|`algo_get_param()`|获取算法参数|

---

### 3\.3 cam\_source — 通过SDK与camera之间交互

**目录：**`cam_source/`

**核心文件：**

|文件|说明|
|---|---|
|`cam_source.h`|相机源抽象基类 CameraSource|
|`sdk_cam_source/sdk_cam_source.h/cpp`|ScepterSDK_Lite 相机实现 SDKCameraSource|
|`sdk_cam_source/ScepterSDK_Lite/`|ScepterSDK_Lite|

---

### 3\.4 communication — 通信传输层

**目录：**`communication/`

**核心文件：**

|文件|说明|
|---|---|
|`base_com.h`|通信基类 BaseCom（抽象接口）|
|`socket_com/socket_com.h/cpp`|TCP Socket 通信实现 SocketTcpCom|

**BaseCom 抽象基类：**

|接口方法|功能|
|---|---|
|`initialize()`|初始化通信通道，注册数据接收回调|
|`is_connected()`|检查连接状态|
|`write()`|发送数据|
|`read()`|读取数据（带超时）|

---

### 3\.5 protocol — 协议解析层（用于上位工具经过协议与app之间实现命令交互）

**目录：**`protocol/radiance_protocol/`

**核心文件：**

|文件|说明|
|---|---|
|`radiance_protocol.h/cpp`|Radiance 协议基类 RadianceProtocol|
|`radiance_protocol_handler.h/cpp`|协议处理器 RadianceProtocolHandler|

---

### 3\.6 general — 通用工具层

**目录：**`general/lib/` 和 `general/platform/`

#### 3\.6\.1 general/lib — 通用库

|子模块|核心文件|功能说明|
|---|---|---|
|**log**|`device_log.h`、`log_engine.h/cpp`|多模块日志系统，支持 14 个模块独立日志宏（Device/Cam/Algo/Proto 等），5 级日志级别（Fatal/Error/Warn/Info/Debug）|
|**json**|`json.h`、`value.h`、`reader.h`、`writer.h` 等|jsoncpp 库，提供 JSON 解析与序列化能力|
|**queue**|`ring_queue.h`|模板环形队列 RingQueue，支持指针交换式零拷贝入队出队，带 peek 遍历能力|
|**file**|`file_common_op.h/cpp`|文件通用操作工具|
|**lock**|`lock.h`|锁工具|
|**misc**|`misc_func.h/cpp`、`startup_args.h/cpp`|工具函数、启动参数解析|
|**version**|`version.h/cpp`|版本信息管理|

#### 3\.6\.2 general/platform — 平台相关

|子模块|核心文件|功能说明|
|---|---|---|
|**opencv**|`include/opencv4/`、`lib1126B/`、`libUbuntu/`|OpenCV 4 计算机视觉库，提供 RK1126B 和 Ubuntu 两个平台版本|
|**signal\_handler**|`sig_handler.h/cpp`、`seg_fault_handler.h/cpp`|信号处理器，支持 SIGINT 优雅退出和段错误（SIGSEGV）捕获与堆栈打印|
|**uart**|`uart_com.h/cpp`|UART 串口通信，支持 RS485 模式（带 DE 引脚控制）|

---

## 四、构建系统

**构建脚本：**`build.sh`

```bash
# 用法
./build.sh <platform> [clean]

# 支持的平台
./build.sh 1126B    # 交叉编译 RK1126B ARM 平台 

# 清理构建
./build.sh 1126B clean
```

**构建输出：**

- 编译输出路径：`ai_common_app_install/`
- 可执行文件：`ai_common_app_install/bin/ai_common_app`
