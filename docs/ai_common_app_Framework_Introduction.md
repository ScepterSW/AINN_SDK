# ai_common_app Framework Introduction

---

## **1. App Execution and Data Output Methods:**

- TCP network output (default)
- UART485 serial output (select 485 mode output via the startup parameter -m) `./ai_common_app -m`

## 2. Overall Architecture

### 2.1 Directory Structure Overview

```
├── CMakeLists.txt          # Top-level build script
├── build.sh                # Build launch script
├── build_configs/          # Platform toolchain configuration
│   ├── 1126B.cmake
│   └── Ubuntu.cmake
├── build/                  # Build output directory
├── device_app/             # Device application layer (main entry)
│   ├── main.cpp
│   ├── device_bridge.h/cpp
│   └── device_config.h/cpp
├── algorithms/             # Algorithm module layer
│   ├── algo_api.h
│   ├── algo_define.h
│   ├── algo_wrapper.h/cpp
│   └── algo_dummy_api.cpp
├── cam_source/             # Camera source layer
│   ├── cam_source.h
│   └── sdk_cam_source/
│       ├── sdk_cam_source.h/cpp
│       └── ScepterSDK_Lite 
├── communication/          # Communication transport layer
│   ├── base_com.h
│   └── socket_com/
│       └── socket_com.h/cpp
├── protocol/               # Protocol parsing layer
│   └── radiance_protocol/
│       ├── radiance_protocol.h/cpp
│       └── radiance_protocol_handler.h/cpp
└── general/                # General utility layer
    ├── lib/
    │   ├── log/            # Logging system
    │   ├── json/           # JSON parsing
    │   ├── queue/          # Ring queue
    │   ├── file/           # File operations
    │   ├── lock/           # Lock utilities
    │   ├── misc/           # Miscellaneous utilities
    │   └── version/        # Version information
    └── platform/
        ├── opencv/         # OpenCV library (multi-platform)
        ├── signal_handler/ # Signal handling
        └── uart/           # Serial communication
```



### 2\.2 Architecture Layering

```
┌─────────────────────────────────────────────────┐
│              device_app（Device application layer, main entry）│
│  main.cpp / device_bridge / device_config       │
├─────────────────────────────────────────────────┤
│              algorithms（Algorithm module layer）│
│  algo_wrapper / algo_api / algo_define          │
├─────────────────────────────────────────────────┤
│              cam_source（Camera source layer）   │
│  CameraSource abstract base class / SDKCameraSource │
├─────────────────────────────────────────────────┤
│           communication（Communication transport layer）│
│  BaseCom abstract base class / SocketTcpCom / UartCom │
├─────────────────────────────────────────────────┤
│            protocol（Protocol parsing layer）    │
│  RadianceProtocol / RadianceProtocolHandler     │
├─────────────────────────────────────────────────┤
│            general（General utility layer）      │
│  log / json / queue / file / lock / misc, etc.  │
└─────────────────────────────────────────────────┘
```

**5 core threads:**

|Thread name|Responsibility|Key operations|
|---|---|---|
|`Ai_cam_sdk`|Camera frame capture|Acquire depth/IR/RGB frames from the Scepter SDK → push into the camera frame queue|
|`AI_In`|Algorithm input|Take frames from the camera queue → format conversion → push to the algorithm library|
|`AI_Out`|Acquisition of algorithm library inference results|Call the algorithm library to process frames → return results via callback|
|`Ai_outdata`|Result output|Take frames from the result queue → protocol encoding → TCP/UART send|
|`Ai_cmd`|Command processing|Receive TCP commands → protocol parsing → execute control → return response|

---

## 3. Detailed Description

### 3\.1 device_app — Device Application Layer

**Directory:** `device_app/`

**Core files:**

|File|Description|
|---|---|
|`main.cpp`|Program main entry, initializes each module and starts the 5 core threads|
|`device_bridge.h/cpp`|Device bridge class, uniformly manages the three modules: camera, algorithm, and configuration|
|`device_config.h/cpp`|Device configuration management, based on JSON configuration file read/write and persistence|

**Key class — DeviceBridge:**

- Bridge pattern design, integrating the camera source (CameraSource), algorithm wrapper (AlgorithmWrapper), and device configuration (DeviceConfig)

- Provides a unified operation interface for AI: start/stop AI, set input image type, switch working mode, etc.

**Key class — DeviceConfig:**

- JSON-based configuration file management
- Supports AI working mode configuration, input data type switches, and AI state persistence

**main\.cpp initialization flow:**

1. Create SDK, algorithm, configuration, and device bridge object instances
2. Initialize the input and output queues
3. Start the camera capture thread (Ai\_cam_sdk)
4. Start the algorithm input thread (AI_In)
5. Register algo_result_callback and start the algorithm result callback thread (AI_Out)
6. Start the result output thread (Ai\_outdata)
7. Start the command processing thread (Ai\_cmd)

---

### 3\.2 algorithms — Algorithm Module Layer

**Directory:** `algorithms/`

**Core files:**

|File|Description|
|---|---|
|`algo_api.h`|Algorithm C interface definition, standardized algorithm library API|
|`algo_define.h`|Algorithm data structure and enum definitions|
|`algo_wrapper.h/cpp`|Algorithm C\+\+ wrapper class AlgorithmWrapper|
|`algo_dummy_api.cpp`|Dummy algorithm implementation (used for debugging / when there is no algorithm library)|
|`CMakeLists.txt`|Algorithm module build configuration, supports multi-platform algorithm library linking|

**Algorithm C interface (algo\_api\.h):**

6 standard C function interfaces; the algorithm library is provided as a dynamic library (\.so):

|Function|Description|
|---|---|
|`algo_initialize()`|Initialize the algorithm library, passing in initialization parameters and the callback function|
|`algo_ctrl_start()`|Start the algorithm processing thread|
|`algo_ctrl_stop()`|Stop the algorithm processing thread|
|`algo_push_frame()`|Push frame data to the algorithm|
|`algo_set_param()`|Set algorithm parameters|
|`algo_get_param()`|Get algorithm parameters|

---

### 3\.3 cam\_source — Interaction Between SDK and Camera

**Directory:** `cam_source/`

**Core files:**

|File|Description|
|---|---|
|`cam_source.h`|Camera source abstract base class CameraSource|
|`sdk_cam_source/sdk_cam_source.h/cpp`|ScepterSDK_Lite camera implementation SDKCameraSource|
|`sdk_cam_source/ScepterSDK_Lite/`|ScepterSDK_Lite|

---

### 3\.4 communication — Communication Transport Layer

**Directory:** `communication/`

**Core files:**

|File|Description|
|---|---|
|`base_com.h`|Communication base class BaseCom (abstract interface)|
|`socket_com/socket_com.h/cpp`|TCP Socket communication implementation SocketTcpCom|

**BaseCom abstract base class:**

|Interface method|Description|
|---|---|
|`initialize()`|Initialize the communication channel, register the data receive callback|
|`is_connected()`|Check the connection status|
|`write()`|Send data|
|`read()`|Read data (with timeout)|

---

### 3\.5 protocol — Protocol Parsing Layer (used for command interaction between the host tool and the app via the protocol)

**Directory:** `protocol/radiance_protocol/`

**Core files:**

|File|Description|
|---|---|
|`radiance_protocol.h/cpp`|Radiance protocol base class RadianceProtocol|
|`radiance_protocol_handler.h/cpp`|Protocol handler RadianceProtocolHandler|

---

### 3\.6 general — General Utility Layer

**Directory:** `general/lib/` and `general/platform/`

#### 3\.6\.1 general/lib — General Library

|Submodule|Core files|Description|
|---|---|---|
|**log**|`device_log.h`, `log_engine.h/cpp`|Multi-module logging system, supporting 14 independent module log macros (Device/Cam/Algo/Proto, etc.), 5 log levels (Fatal/Error/Warn/Info/Debug)|
|**json**|`json.h`, `value.h`, `reader.h`, `writer.h`, etc.|jsoncpp library, providing JSON parsing and serialization capabilities|
|**queue**|`ring_queue.h`|Template ring queue RingQueue, supporting pointer-swap zero-copy enqueue/dequeue, with peek traversal capability|
|**file**|`file_common_op.h/cpp`|Common file operation utilities|
|**lock**|`lock.h`|Lock utilities|
|**misc**|`misc_func.h/cpp`, `startup_args.h/cpp`|Utility functions, startup argument parsing|
|**version**|`version.h/cpp`|Version information management|

#### 3\.6\.2 general/platform — Platform Related

|Submodule|Core files|Description|
|---|---|---|
|**opencv**|`include/opencv4/`, `lib1126B/`, `libUbuntu/`|OpenCV 4 computer vision library, providing RK1126B and Ubuntu platform versions|
|**signal\_handler**|`sig_handler.h/cpp`, `seg_fault_handler.h/cpp`|Signal handler, supporting SIGINT graceful exit and segmentation fault (SIGSEGV) capture with stack trace printing|
|**uart**|`uart_com.h/cpp`|UART serial communication, supporting RS485 mode (with DE pin control)|

---

## 4. Build System

**Build script:** `build.sh`

```bash
# Usage
./build.sh <platform> [clean]

# Supported platforms
./build.sh 1126B    # Cross-compile for the RK1126B ARM platform

# Clean build
./build.sh 1126B clean
```

**Build output:**

- Compilation output path: `ai_common_app_install/`
- Executable file: `ai_common_app_install/bin/ai_common_app`
