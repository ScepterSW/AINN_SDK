# AINN Camera Quick Start Guide

## 1 Introduction

For some models in the Vzense TOF series cameras, the computing power is already open. By combining advanced ToF and RGB sensor technologies, these cameras provide a series of high-quality image data, including depth maps, grayscale images, color images, point clouds, and precisely registered images, satisfying diverse machine vision requirements. The platform integrates an efficient quad-core ARM Cortex-A53 processor and a powerful 3.0Tops NPU, capable of running mainstream deep learning algorithms with localized deployment.

Cameras of this kind simplify customer development, enabling developers to quickly deploy and verify their own machine vision models. They significantly reduce the complexity of hardware selection, driver configuration, and software development, freeing users from tedious technical details so they can focus on product innovation and development, accelerating the transition from prototype to market.

### 1.1 Software Architecture

The main difference between AINN-series cameras and standard cameras is the addition of the **AI algorithm module**, which opens up network-based ADB, SSH, and SFTP debugging functions for developers to develop and debug conveniently and quickly achieve edge deployment of AI algorithms.

![vs](assets/vs_AINN.png)

**Feature Comparison:**

| Feature             | Standard Camera | AINN Camera |
| ------------------- | --------------- | ----------- |
| Depth Sensor        | ✔               | ✔           |
| Color Sensor        | ✔               | ✔           |
| Depth Color Mapping | ✔               | ✔           |
| Gigabit Ethernet    | ✔               | ✔           |
| ScepterSDK          | ✔               | ✔           |
| ScepterGUITool      | ✔               | ✔           |
| NPU                 | ❌              | ✔           |
| ADB                 | ❌              | ✔           |
| SSH                 | ❌              | ✔           |
| SFTP                | ❌              | ✔           |

## 2 Development Workflow

AINN cameras support most common deep learning algorithms, making it convenient for developers to convert and use their existing models directly.

The verified algorithm models are as follows:

| Model  | Repository                                       | Scenario         |
| ------ | ------------------------------------------------ | ---------------- |
| yolov5 | https://github.com/airockchip/yolov5             | Object detection |
| yolov8 | https://github.com/airockchip/ultralytics_yolov8 | Object detection |
| TBC    | TBC                                              | TBC              |

The development workflow for a vision project using an AINN camera is as follows:

![process](assets/process.png)

**Model preparation:**

Prepare the onnx model and a certain number of training images.

**Environment setup:**

Set up the Python and C/C++ development environments.

**Model conversion:**

Convert the onnx format model to the rknn format model.

**Model verification:**

Use Python and C/C++ test programs to verify the rknn model with images.

**Model deployment:**

Deploy the rknn model to the camera.



The following uses the vzense prebuilt algorithm library as an example to describe the development workflow.

### 2.1 Model Preparation

Export the model that has passed testing and verification on the PC to onnx format, and extract a certain number of representative images from the training dataset to form a quantization dataset.

- onnx model file, for example: vzense_box.onnx.

- 100~500 training images (annotation files not required)

> Currently, the AINN_SDK package only supports conversion of onnx format models for the time being. For models in other formats, please contact FAE.

### 2.2 Development Environment Setup

The development environment needs to be set up in a Linux environment; the Ubuntu 22.04 LTS operating system is recommended.

Setting up the development environment includes the following parts:

- Debugging tools: Install tools such as ADB, SSH, and SFTP and their dependencies, used for development debugging and data transmission.

- Python part: Set up the Python development environment, used for model conversion and verification.

- C/C++ part: Set up the C/C++ compilation environment, used for cross-compilation and testing of the algorithm library.

> The steps to set up the development environment are rather tedious. To make it convenient for users, we have packaged the development environment into a Docker image. Users can use this image to create a container and develop directly.
>
> For specific usage, please refer to [2.2.2 Docker Image] in this chapter.

#### **2.2.1 Download the Development Kit**

Development kit repository address:

https://github.com/ScepterSW/AINN_SDK

Development kit structure:

```
├── AINN_SDK
│   ├── 0_environments
│   │   └── readme.txt
│   ├── 1_model_convert
│   │   ├── datasets
│   │   │   ├── custom
│   │   │   ├── vzense_box
│   │   │   └── yolo
│   │   └── python
│   │   │   ├── py_utils
│   │   │   ├── vzense_box
│   │   │   └── yolov5
│   │   │   └── yolov8
│   ├── 2_deploy
│   │   ├── algLib
│   │   ├── build.conf
│   │   ├── build.sh
│   │   ├── CMakeLists.txt
│   │   └── algLib_test_example
│   ├── docs
│   │   ├── assets
│   │   ├── AI Lib Programming Guide.pdf
│   │   └── AINN Camera Quick Start Guide.pdf
```


- 0_environments: Resource files required to set up the development environment

  - readme.txt: Resource file download address.
  
- 1_model_convert: Scripts and resources used during model conversion
  
  - datasets: Dataset used for quantizing the loaded floating-point model
  - python/py_utils: General-purpose Python scripts used in model conversion
  - python/vzense_box: Example of converting a single-class (camera box) object detection model based on yolov5s
  - python/yolov5: yolov5 model conversion example
  - python/yolov8: yolov8 model conversion example
  
- 2_deploy: Source code of the C/C++ algorithm module and offline test program
  
  - algLib: Source code of the C/C++ algorithm module example
  
  - build.conf: Configuration file of the build script
  
  - build.sh: Build script
  
  - CMakeLists.txt: Build configuration file for algLib and algLib_test_example
  
  - algLib_test_example: Source code of the offline test program for detecting the camera box
- docs: Documentation

#### **2.2.2 Docker Image**

The steps to set up the environment are rather tedious, and installing unsuitable versions may make the development environment unusable. It is recommended to download the packaged development environment Docker image, then create a container to develop directly. The Docker image already contains all debugging tools, Python development packages, C/C++ compilation toolchains, etc. required for AINN development. The installation method is also relatively simple; please refer to the following steps:

1. Install Docker

   Please install Docker according to the official Docker website: https://docs.docker.com/install/linux/docker-ce/ubuntu/

   > Installing Docker differs for different host machines such as Ubuntu and WSL2. Please choose an appropriate installation method according to your own situation.

2. Download the image

   Download address: https://sourceforge.net/projects/ainn-sdk/files/Environments/. The image archive is named in the format: ainn_development_environment_docker_v[xxxx].tar.gz. Select the latest version archive to download, then import the image.
   
   Below is an example:
   
   ```shell
   # Import the image
   $ sudo docker load -i ainn_development_environment_docker_v26.08.1.tar.gz
   a2d980ec35a2: Loading layer [==================================>] 4.608kB/4.608kB
   Loaded image: vzense/ainn:26.08.1
   
   # View images
   $ sudo docker images
   REPOSITORY       TAG        IMAGE ID       CREATED         SIZE
   vzense/ainn     26.08.1    92b2b404b3c4   5 hours ago     5.75GB
   ```
   
3. Create and enter a container. Below is an example:

   ```shell
   # docker run: start a new container
   # -itd: i: interactive mode; t: allocate a pseudo-terminal; d: run in the background
   # -v <user path>/AINN_SDK:/AINN_SDK: -v: used to mount a volume, i.e., mount the host's filesystem directory into the container; <user path>/AINN_SDK:/AINN_SDK: means the extracted AINN_SDK development kit is mounted to the container's /AINN_SDK directory. In this way, changes to the /AINN_SDK directory inside the container will be reflected in the host's <user path>/AINN_SDK directory, and vice versa.
   # --net=host: specify the container network mode as host mode
   # --name ainn-26.08.1: specify the name of the new container as ainn-26.08.1.
   # vzense/ainn:26.08.1: the image used when creating the container.
   # /bin/bash: specify the command to execute after the container starts. In this way, after the container starts, developers get an interactive command-line interface.
   $ sudo docker run -itd -v <user path>/AINN_SDK:/AINN_SDK --net=host --name ainn-26.08.1 vzense/ainn:26.08.1 /bin/bash
   
   # Log in to the created container ainn-26.08.1
   $ sudo docker exec -it ainn-26.08.1 /bin/bash
   ```

#### **2.2.3 Debugging Tools**

The camera supports the ADB and SSH/SFTP debugging tools. Through them, users can execute commands on the camera and transfer files between the camera and the PC.

ADB functions equivalently to SSH/SFTP. During development, users can choose the tool that suits them according to their own habits.

Note: ADB on the camera side is disabled by default. To enable it, log in via SSH and execute /usr/bin/adb_server_start.

> For users of the Docker image, the image already contains these tools, so there is no need to install them yourself. You can skip this part.



**ADB usage introduction**:

The following uses the Ubuntu 22.04 system as an example to introduce common ADB commands.

```shell
# Install adb
$ sudo apt install adb

# Connect to the device; the device's default IP address is 192.168.1.101
$ adb connect 192.168.1.101:5555

# View already connected devices
$ adb devices

# Copy files from the host to the AINN camera, adb push <local file>  <device path>
$ adb push ./install/* /userdata/algorithm_data/ai_common_app_install

# Copy files from the AINN camera to the host, adb pull <device file>  <local path>
$ adb pull /userdata/algorithm_data/ai_common_app_install/ALG.txt ./

# Log in to the device's backend
# When only one device is connected
$ adb shell
# When multiple devices are connected, use -s ip to specify the device
$ adb -s 192.168.1.101 shell

# Exit the backend
root@rv1126b-buildroot:~# exit
```



**SSH/SFTP usage introduction:**

The AINN camera supports SSH/SFTP access over the local network for backend command execution and file transfer. 

The username and password for SSH/SFTP login are as follows:

```
Username: root
Password: :RGBDVideo
```

The following uses the Ubuntu 22.04 system as an example to introduce the use of SSH/SFTP.

```shell
# Install SSH
$ sudo apt install openssh-server

# Log in via SSH
$ ssh root@192.168.1.101
root@192.168.1.101's password: 
root@rv1126b-buildroot:~#

# Exit the backend
root@rv1126b-buildroot:~# exit
Connection to 192.168.1.101 closed.

# Log in via SFTP
$ sftp root@192.168.1.101
root@192.168.1.101's password: 
Connected to 192.168.1.101.
sftp> 

# Copy files from the host to the AINN camera, put -r <local file>  <device path>
sftp> put -r /AINN_SDK/2_deploy/install/* /userdata/algorithm_data/ai_common_app_install

# Copy files from the AINN camera to the host, get -r <device file>  <local path>
sftp> get -r /userdata/algorithm_data/ai_common_app_install/* /AINN_SDK/2_deploy/install/

# Exit SFTP
sftp> exit
```

> The AINN camera also supports graphical SSH/SFTP tools; you can choose according to your personal usage habits.



#### **2.2.4 Python Environment Setup**

The Python development environment requires many tools to set up, and needs to download over the network. It is mainly used for model conversion and verification. The installation steps are as follows:

> For users of the Docker image, the image already contains all development packages and libraries, so there is no need to install them yourself. You can skip this part. 
>

1. Install Python 3.10 and pip3

   Due to tool version dependencies, Python v3.10 must be used.

   ```shell
   # Configure the Tsinghua University apt source (applicable to Ubuntu 22.04 Jammy)
   $ sudo sed -i 's@//.*archive.ubuntu.com@//mirrors.tuna.tsinghua.edu.cn@' /etc/apt/sources.list && sudo sed -i 's@//.*security.ubuntu.com@//mirrors.tuna.tsinghua.edu.cn@' /etc/apt/sources.list
   
   # Install python3.10
   $ sudo apt update
   $ sudo apt install python3.10 python3.10-dev python3.10-distutils -y
   
   # Install pip3
   $ sudo apt install python3-pip
   
   # Install opencv dependency packages
   $ sudo apt install libgl1-mesa-glx
   $ sudo apt install libglib2.0-0
   ```
   
2. Install Python dependencies

   ```shell
   $ pip3 install torch==1.11.0+ -f https://download.pytorch.org/whl/torch_stable.html
   $ pip3 install onnx==1.17.0
   $ pip3 install onnxruntime==1.19.2 -i https://pypi.tuna.tsinghua.edu.cn/simple
   ```

3. Download and install the RKNN-Toolkit package. Download address: https://sourceforge.net/projects/ainn-sdk/files/Environments/. The RKNN-Toolkit package is named in the format: rknn_toolkit-[xxxx]-cp[xx]-cp[xx]-[platform].whl. Please select the latest version to download.

   ```shell
   # After downloading the rknn_toolkit package, install it using pip
   $ pip3 install <user path>/rknn_toolkit2-2.3.2-cp310-cp310-manylinux_2_17_x86_64.manylinux2014_x86_64.whl
   ```

   Check whether RKNN-Toolkit is installed successfully. If import RKNN succeeds, the installation is successful; otherwise, it is not.

   ```shell
   # Check whether RKNN-Toolkit is installed successfully
   $ python3
   Python 3.10.12 (main, Mar  3 2026, 11:56:32) [GCC 11.4.0] on linux
   Type "help", "copyright", "credits" or "license" for more information.
   >>> from rknn.api import RKNN
   >>>   
   >>>exit()
   # Create a python symlink
   $ which python3
   /usr/bin/python3
   $ sudo ln -s /usr/bin/python3 /usr/local/bin/python
   $ python
   Python 3.10.12 (main, Mar  3 2026, 11:56:32) [GCC 11.4.0] on linux
   Type "help", "copyright", "credits" or "license" for more information.
   >>> 
   ```



#### **2.2.5 C/C++ Environment Setup**

The C/C++ compilation environment is used for cross-compilation and testing of the C++ algorithm library. It requires installing cmake and copying and configuring the cross-compilation toolchain.

> For users of the Docker image, the image already contains everything, so there is no need to install it yourself. You can skip this part.

**Install cmake:**

```shell
$ sudo apt install cmake -y
```

**Configure the cross-compilation toolchain:**

Download address: https://sourceforge.net/projects/ainn-sdk/files/Environments/. The cross-compilation toolchain archive is named in the format: ainn_cross_precompiler_v[xxxx].tar.gz. Select the latest version to download, and extract it to the AINN_SDK/0_environments folder.

```shell
# Copy the downloaded cross-compilation toolchain to the AINN_SDK/0_environments directory
$ cp ainn_cross_precompiler_v26.05.1.tar.gz <user path>/AINN_SDK/0_environments

# Enter the AINN_SDK/0_environments directory
$ cd <user path>/AINN_SDK/0_environments

# Extract the cross-compilation toolchain
$ tar -xzvf ainn_cross_precompiler_v26.05.1.tar.gz 
```

In [2.5 C/C++ Model Verification], the cross-compilation tool directory needs to be configured in build.conf.



### 2.3 Model Conversion

Model conversion is the process of converting the onnx model exported from training into an rknn model that can run on the NPU. The more important processes include model parameter quantization and model precompilation.

![model_convert](assets/model_convert.png)

**Model quantization**

Model quantization converts the model's weight parameters from floating-point numbers to integers, reducing the storage space occupied during deployment and achieving faster inference speed. During model quantization, a quantization dataset is needed to compute the quantization parameters required for the inference results. Therefore, the data in the dataset is best taken as a representative subset from the training set or validation set, with a recommended number of 100~500 images.

**Precompilation**

Before model deployment, the ordinary RKNN model is loaded onto the device-side NPU, a runtime graph is built according to the network structure, and then it is converted into instructions that can run on the NPU. The generated content is then serialized and saved to an rknn file. This process is called model precompilation, and the saved file is the rknn precompiled model. When deploying with a precompiled model on the device, the NPU model loading time can be greatly reduced, bringing the model initialization time down to within 1 second.

Taking the vzense prebuilt camera box object detection model as an example, the reference operation steps are as follows:

1. Copy the model prepared in [2.1 Model Preparation] to the AINN_SDK/1_model_convert/python/vzense_box/model directory.

   ```shell
   $ ls AINN_SDK/1_model_convert/python/vzense_box/model
   vzense_box.onnx
   ```
   
2. Copy the quantization dataset prepared in [2.1 Model Preparation] to the AINN_SDK/1_model_convert/datasets/vzense_box directory, and organize the image names into AINN_SDK/1_model_convert/datasets/vzense_box/vzense_box.txt.

3. Modify the configuration items in the AINN_SDK/1_model_convert/python/vzense_box/convert.py file.

   
   The configuration items in the convert.py file are described as follows:
   
   | Configuration Parameter | Description                                                 |
   | ----------------------- | ----------------------------------------------------------- |
   | MODEL_FILE_PATH         | Path of the model file to be converted.                     |
   | DATASET_CONFIG_PATH     | Configuration file of the quantization data needed during model conversion. |
   | OUT_PATH                | Output path of the model conversion result.                 |


4. Execute the script to perform model conversion

   > To reduce the camera's baseline load and improve conversion efficiency, please use ScepterGUITool to set the camera's Stream state to OFF in advance.

   ```shell
   # Execute the script to convert the model, python <user path>/AINN_SDK/1_model_convert/python/vzense_box/convert.py
   $ python AINN_SDK/1_model_convert/python/vzense_box/convert.py 
   ********** config **********
   target_platform =  rv1126b
   model_type =  yolov5
   model_file_path =  /AINN_SDK/1_model_convert/python/vzense_box/./model/vzense_box.onnx
   dataset =  /AINN_SDK/1_model_convert/python/vzense_box/../../datasets/vzense_box/vzense_box.txt
   out_path =  /AINN_SDK/1_model_convert/python/vzense_box/./out
   *************************
   I rknn-toolkit2 version: 2.3.2
   --> Config model
   done
   --> Loading model
   I Loading : 100%|███████████████████████████| 121/121 [00:00<00:00, 29369.84it/s]
   done
   --> Building model
   I OpFusing 0: 100%|█████████████████████████| 100/100 [00:00<00:00, 8502.37it/s]
   I OpFusing 1 : 100%|████████████████████████| 100/100 [00:00<00:00, 4375.26it/s]
   I OpFusing 2 : 100%|████████████████████████| 100/100 [00:00<00:00, 3960.14it/s]
   W build: found outlier value, this may affect quantization accuracy
   	const name          abs_mean    abs_std     outlier value
   	onnx::Conv_290      0.63        1.22        18.232      
   I GraphPreparing : 100%|████████████████████| 149/149 [00:00<00:00, 20191.64it/s]
   I Quantizating : 100%|██████████████████████| 149/149 [00:01<00:00, 136.15it/s]
   W build: The default input dtype of 'images' is changed from 'float32' to 'int8' in rknn model for performance!
   Please take care of this change when deploy rknn model with Runtime API!
   W build: The default output dtype of 'output' is changed from 'float32' to 'int8' in rknn model for performance!
   Please take care of this change when deploy rknn model with Runtime API!
   W build: The default output dtype of '286' is changed from 'float32' to 'int8' in rknn model for performance!
   Please take care of this change when deploy rknn model with Runtime API!
   W build: The default output dtype of '288' is changed from 'float32' to 'int8' in rknn model for performance!
   Please take care of this change when deploy rknn model with Runtime API!
   I rknn building ...
   I rknn building done.
   done
   --> Exporting rknn model: /AINN_SDK/1_model_convert/python/vzense_box/./out/vzense_box.rknn
   done
   ```
   
5. Once the conversion script has executed correctly, the successfully converted model file can be found at the path: AINN_SDK/1_model_convert/python/vzense_box/out.

   ```shell
   $ ls AINN_SDK/1_model_convert/python/vzense_box/out
   vzense_box.rknn
   ```
   

### 2.4 Python Model Verification

Model verification uses a Python script to test the rknn model with images and observe whether the model's initialization and prediction results meet expectations.

Taking the vzense prebuilt camera box object detection model as an example, the reference operation steps are as follows:

> Assume that step [2.3 Model Conversion] has been completed and vzense_box.rknn has been generated.

1. Modify the configuration items in the AINN_SDK/1_model_convert/python/vzense_box/test.py file.

   
   The configuration items in the test.py file are described as follows:
   
   | Configuration Parameter | Description                                                 |
   | ----------------------- | ----------------------------------------------------------- |
   | MODEL_FILE_PATH         | Path of the rknn model file used for testing.               |
   | TEST_IMAGE_PATH         | The image used for testing.                                 |
   | OUT_PATH                | Output path of the detection result.                        |
   | DEVICE_IP               | IP address of the device connected when testing the rknn model. The default is 192.168.1.101. |
   
2. Use adb connect to connect to the device, and execute the script to perform model verification.

   > To reduce the camera's baseline load and improve verification efficiency, please use ScepterGUITool to set the camera's Stream state to OFF in advance.

   ```shell
   # Connect to the device
   $ adb connect 192.168.1.101:5555
   connected to 192.168.1.101:5555
   
   # python <user path>/AINN_SDK/1_model_convert/python/vzense_box/test.py
   $ python /AINN_SDK/1_model_convert/python/vzense_box/test.py
   ********** config **********
   model_type =  yolov5
   model_file_path =  /AINN_SDK/1_model_convert/python/vzense_box/./out/vzense_box.rknn
   test_img_path =  /AINN_SDK/1_model_convert/python/vzense_box/./model/Color.jpg
   device_id =  192.168.1.101:5555
   out_path =  /AINN_SDK/1_model_convert/python/vzense_box/./out
   *************************
   I rknn-toolkit2 version: 2.3.2
   --> Init runtime environment
   adb: unable to connect for root: closed
   I target set by user is: rv1126b
   I Get hardware info: target_platform = rv1126b, os = Linux, aarch = aarch64
   I Check RV1126B board npu runtime version
   I Starting ntp or adb, target is RV1126B
   I Start adb...
   I Connect to Device success!
   I NPUTransfer(531): Starting NPU Transfer Client, Transfer version 2.2.2 (12abf2a@2024-09-02T03:22:41)
   I NPUTransfer(531): TransferBuffer: min aligned size: 1024
   D RKNNAPI: ==============================================
   D RKNNAPI: RKNN VERSION:
   D RKNNAPI:   API: 2.3.2 (1842325 build@2025-03-30T09:55:23)
   D RKNNAPI:   DRV: rknn_server: 2.3.2 (1842325 build@2025-03-30T09:54:34)
   D RKNNAPI:   DRV: rknnrt: 2.3.2 (429f97ae6b@2025-04-09T09:09:27)
   D RKNNAPI: ==============================================
   D RKNNAPI: Input tensors:
   D RKNNAPI:   index=0, name=images, n_dims=4, dims=[1, 320, 320, 3], n_elems=307200, size=307200, w_stride = 0, size_with_stride = 0, fmt=NHWC, type=INT8, qnt_type=AFFINE, zp=-128, scale=0.003922
   D RKNNAPI: Output tensors:
   D RKNNAPI:   index=0, name=output, n_dims=4, dims=[1, 18, 40, 40], n_elems=28800, size=28800, w_stride = 0, size_with_stride = 0, fmt=NCHW, type=INT8, qnt_type=AFFINE, zp=-128, scale=0.003922
   D RKNNAPI:   index=1, name=286, n_dims=4, dims=[1, 18, 20, 20], n_elems=7200, size=7200, w_stride = 0, size_with_stride = 0, fmt=NCHW, type=INT8, qnt_type=AFFINE, zp=-128, scale=0.003922
   D RKNNAPI:   index=2, name=288, n_dims=4, dims=[1, 18, 10, 10], n_elems=1800, size=1800, w_stride = 0, size_with_stride = 0, fmt=NCHW, type=INT8, qnt_type=AFFINE, zp=-128, scale=0.003922
   done
   /AINN_SDK/1_model_convert/python/vzense_box/./model/Color.jpg (480, 640, 3)
   vzense box @ (328 275 405 346) 0.902
   Detection result save to /AINN_SDK/1_model_convert/python/vzense_box/./out/Color.jpg
   ```
   
3. After successful model verification, the result is saved under the AINN_SDK/1_model_convert/python/vzense_box/out directory.
   
   The result file in this example is AINN_SDK/1_model_convert/python/vzense_box/out/Color.jpg, and the effect is shown in the figure below:
   
   <img src="assets/Color.jpg" alt="Color" style="zoom:80%;" />
   
   

### 2.5 C/C++ Model Verification

C/C++ model verification can test the model's detection effect under the C/C++ language, and can also combine model detection results with the depth image, using offline data to fully test the entire algorithm flow.

The C/C++ test code is in the AINN_SDK/2_deploy directory and must be compiled before it can be run on the device.

Taking the vzense prebuilt camera box object detection model as an example, the reference operation steps are as follows:

1. Copy the rknn model generated in [2.3 Model Conversion] to the AINN_SDK/2_deploy/algLib_test_example/model directory.

   ```shell
   $ ls AINN_SDK/2_deploy/algLib_test_example/model
   vzense_box.rknn
   ```
   
2. Copy the test images to the AINN_SDK/2_deploy/algLib_test_example/testdata directory.

   ```shell
   # Color.jpg: color image, used to test the model recognition effect
   # DepthImgToColorSensor.png: depth image aligned with the test image, used to compute the 3D position of the detected box
   $ls AINN_SDK/2_deploy/algLib_test_example/testdata
   Color.jpg  DepthImgToColorSensor.png
   ```
   
3. Modify the build configuration file AINN_SDK/2_deploy/build.conf.

   
   build.conf contains the resources needed to build the C/C++ test program. Its configuration items are described in the table below. Developers need to modify the configuration file according to their own requirements.
   
   | Configuration Parameter | Description                                                  |
   | :---------------------- | ------------------------------------------------------------ |
   | CROSS_COMPILER_PATH     | Cross-compilation toolchain directory.<br>Users of the Docker environment need not modify the configuration.<br/>Non-Docker users, please modify the configuration according to the extraction path of the cross-compilation tool in [2.2.3 Debugging Tools]. |
   | CAMERA_TYPE             | Supported camera types. Can be filled in with: ds63, nyx320, and other cameras integrating the rv1126b computing platform. |
   | MODEL_TYPE              | Supported test model types. Can be filled in with: yolov5, yolov8, vzense_box |
   | MODEL_FILE_PATH         | Model file path. Can be filled in with: ./algLib_test_example/model/custom.rknn |
   | TEST_IMAGE_PATH         | Test image directory. Can be filled in with: ./algLib_test_example/testdata |
   | BUILD_ALGLIB            | Whether to build the algorithm library. Can be filled in with: 0/1, 0: do not build; 1: build. |
   | BUILD_LIBTEST           | Whether to build the algorithm library test program. Can be filled in with: 0/1, 0: do not build; 1: build. |
   
4. Use the ./build.sh script to compile the algorithm library and the offline test program. Assuming the DS63 camera is used, after compilation is complete, all resources for testing are copied to the AINN_SDK/2_deploy/install directory. In the AINN_SDK/2_deploy directory, an algorithm package ainn_boxDetection_Verxx_x_x_ds63.tar is also generated. Only after the algorithm library is verified to be fine is it necessary to import this algorithm package into the camera.

   ```shell
   # Example in the Docker environment
   $ cd /AINN_SDK/2_deploy
   $ ./build.sh  
   ===================================
   GCC_COMPILER=/cross_compiler_toolchain/gcc-arm-13.0-2025.09-x86_64-aarch64-none-linux-gnu/bin/aarch64-buildroot-linux-gnu
   CAMERA_TYPE=ds63
   MODEL_TYPE=vzense_box
   BUILD_TYPE=Release
   INSTALL_DIR=/AINN_SDK/2_deploy/install/ds63
   BUILD_DIR=/AINN_SDK/2_deploy/build
   ===================================
   /AINN_SDK/2_deploy/build
   -- The C compiler identification is GNU 13.3.0
   -- The CXX compiler identification is GNU 13.3.0
   -- Detecting C compiler ABI info
   -- Detecting C compiler ABI info - done
   -- Check for working C compiler: /cross_compiler_toolchain/gcc-arm-13.0-2025.09-x86_64-aarch64-none-linux-gnu/bin/aarch64-buildroot-linux-gnu-gcc - skipped
   -- Detecting C compile features
   -- Detecting C compile features - done
   -- Detecting CXX compiler ABI info
   -- Detecting CXX compiler ABI info - done
   -- Check for working CXX compiler: /cross_compiler_toolchain/gcc-arm-13.0-2025.09-x86_64-aarch64-none-linux-gnu/bin/aarch64-buildroot-linux-gnu-g++ - skipped
   -- Detecting CXX compile features
   -- Detecting CXX compile features - done
   -- Release
   -- +++++++++++++++++++++
   -- MODEL_TYPE: vzense_box
   -- +++++++++++++++++++++
   -- OpenCV_DIR=/AINN_SDK/2_deploy/algLib/3rdparty/opencv/share/OpenCV
   -- Found OpenCV: /AINN_SDK/2_deploy/algLib/3rdparty/opencv (found version "3.4.5") 
   -- OpenCV_LIBS=opencv_calib3dopencv_coreopencv_features2dopencv_imgcodecsopencv_imgprocopencv_video
   -- OpenCV_DIR=/AINN_SDK/2_deploy/algLib_test_example/../algLib/3rdparty/opencv/share/OpenCV
   -- OpenCV_LIBS=opencv_calib3dopencv_coreopencv_features2dopencv_imgcodecsopencv_imgprocopencv_video
   -- Configuring done
   -- Generating done
   -- Build files have been written to: /AINN_SDK/2_deploy/build
   [  8%] Building CXX object algLib/CMakeFiles/alg.dir/Src/image_process.cpp.o
   ……
   [100%] Built target algLib_test_example
   Install the project...
   -- Install configuration: "Release"
   -- Installing: /AINN_SDK/2_deploy/install/ds63/./algLib_test_example
   -- Up-to-date: /AINN_SDK/2_deploy/install/ds63/./algLib_test_example
   -- Installing: /AINN_SDK/2_deploy/install/ds63/./config/algLib_test_example.json
   ds63/
   ds63/lib/
   ds63/lib/libalg.so
   ds63/config/
   ds63/config/algLib_test_example.json
   ds63/cam_config/
   ds63/cam_config/user_config.json
   ds63/algLib_test_example
   ds63/testdata/
   ds63/testdata/DepthImgToColorSensor.png
   ds63/testdata/Color.jpg
   ds63/model/
   ds63/model/test.rknn
   ```
   
   
   File descriptions under the install directory:
   
   ```shell
    ├── algLib_test_example
    ├── bin
    │   └── ai_common_app
    ├── config
    │   ├── algLib_test_example.json
    │   └── config.json
    ├── lib
    │   └── libalg.so
    ├── model
    │   └── test.rknn
    └── testdata
        ├── Color.jpg
        └── DepthImgToColorSensor.png
   ```
   
   
   - **algLib_test_example:** Offline test program, which can output the detection box and 3D coordinates of the detected box.
   - **bin/ai_common_app:** General-purpose AI algorithm program.
   - **config/algLib_test_example.json:** Configuration file of the offline test program, mainly configuring the test image path and the intrinsics/extrinsics of the camera lens corresponding to the test image.
   - **config/config.json:** General AI algorithm parameters, mainly configuring algorithm enablement, working mode, input image types required by the algorithm, and whether to start streaming at boot.
   - **lib/libalg.so:** Algorithm dynamic library.
   - **model/test.rknn:** The model for detecting the box, i.e., the model copied in step 1, which is renamed to test.rknn when copied.
   - **testdata:** Test images.
   
   Among these, the complete configurable content of config.json is as follows:
   
   ```json
   {
   	"AINN":	{
   		"Enable": 1,//0,1
   		"AIModuleMode": "ContinuousRunMode",//"ContinuousRunMode","SingleRunMode","SingleReportMode"
   		"InputFrameType":	["Depth","IR", "Color", "TransformedDepth", "TransformedColor"],
   		"PoweronCapture":	true //true, false
   	}
   }
   ```
   
5. Copy the files under the install directory to the device's **/userdata/algorithm_data/ai_common_app_install** directory and perform testing.

   ```
   # Connect to the device
   $ adb connect 192.168.1.101:5555
   connected to 192.168.1.101:5555
   
   # Create the test directory on the device 
   $ adb shell mkdir /userdata/algorithm_data/ai_common_app_install
   
   $ adb push /AINN_SDK/2_deploy/install/. /userdata/algorithm_data/ai_common_app_install
   ```
   
   Execute the test program on the device side.
   
   ```shell
   # Access the device shell. If multiple adb devices are connected, please use adb -s ip:5555 shell to specify the device (e.g., adb -s 192.168.1.101:5555 shell).
   $ adb shell
   
   # Navigate to the /userdata/algorithm_data/ai_common_app_install directory and view the file directory
   $ cd /userdata/algorithm_data/ai_common_app_install
   
   # Test algLib_test_example
   $ ./algLib_test_example
   logPath:/userdata/algorithm_data/ai_common_app_install/ALG.txt
   timestamp:1609651462509, result_len:16
    Alg_info: start 
   timestamp:1844323, result_len:587
    {
           "mark" : 
           {
                   "label" : 
                   [
                           {
                                   "origin" : 
                                   [
                                           330,
                                           274
                                   ],
                                   "text" : "vzense box"
                           },
                           {
                                   "origin" : 
                                   [
                                           330,
                                           310
                                   ],
                                   "text" : "157, 250, 1490"
                           }
                   ],
                   "line" : 
                   [
                           [
                                   330,
                                   274,
                                   404,
                                   274
                           ],
                           [
                                   404,
                                   274,
                                   404,
                                   346
                           ],
                           [
                                   404,
                                   346,
                                   330,
                                   346
                           ],
                           [
                                   330,
                                   346,
                                   330,
                                   274
                           ]
                   ],
                   "point" : 
                   [
                           [
                                   367,
                                   310
                           ]
                   ],
                   "title" : 
                   {
                           "origin" : 
                           [
                                   200,
                                   25
                           ],
                           "text" : "count:  1"
                   }
           },
           "timestamp" : 1609651462546
   }
    
   timestamp:1609651463547, result_len:15
    Alg_info: stop 
   ```
   

​		After successful testing, you can find the model detection result result.png in the camera's /userdata/algorithm_data/ai_common_app_install directory.

6. Use adb pull on the PC side to obtain the test result image result.png and view it.

   ```shell
   $ adb pull /userdata/algorithm_data/ai_common_app_install/result.png ./
   ```
   
   <img src="assets/result.png" alt="result" style="zoom: 100%;" />
   
7. Users who need to develop a custom AI Lib library, please refer to the document "AI Lib Programming Guide.pdf".

   
   


### 2.6 Model Deployment

/userdata/algorithm_data/ai_common_app_install is the directory opened up for users to deploy algorithm resources. Users can store their own developed algorithm libraries, model files, configuration files, log files, etc. here for centralized management. Moreover, when upgrading firmware subsequently, the upgrade tool will not modify this directory. A typical /userdata/algorithm_data/ai_common_app_install directory structure is as follows:

```shell
userdata/algorithm_data/ai_common_app_install
|-- ALG.txt
├── bin
│   └── ai_common_app
|-- config
|   `-- config.json
|-- lib
|   `-- libalg.so
|-- model
|   `-- test.rknn
```

The following table explains the files under the /userdata/algorithm_data/ai_common_app_install directory:

| File name             | Description                                                  |
| --------------------- | ------------------------------------------------------------ |
| **bin/ai_common_app** | General AI app. **The directory structure and file name must be bin/ai_common_app**, otherwise the App will fail to start, making it impossible to invoke the algorithm. This file does not need to be modified. |
| **lib/libalg.so**     | Algorithm library file. **The directory structure and file name must be lib/libalg.so**, otherwise the App will fail to invoke the algorithm because it cannot find the algorithm library. |
| model/test.rknn       | The model file that the algorithm library depends on. It is recommended to place the model file under the /userdata/algorithm_data/ai_common_app_install/model directory. |
| config/config.json    | The configuration file that the algorithm library depends on. **The directory structure and file name must be config/config.json**, otherwise the App will fail to read and write the **algorithm configuration parameters** because it cannot find the configuration file. |
| ALG.txt               | The log file generated by the algorithm library. It is recommended to limit the file size to prevent continuous log growth that could exhaust storage. |

After users deploy the algorithm to the camera, they can view the algorithm results on the PC using ScepterSDK.

Before deploying and verifying their own machine vision model, developers may need to adjust the camera's frame rate, image resolution, filter parameters, etc., according to their application scenario. At this point, it is standard camera parameter adjustment, and you can use ScepterGUITool to set the camera parameters.

Start ScepterGUITool, connect to the camera, and set the camera-related parameters. The camera parameters only need to be imported once.

<img src="assets/ScepterGUITool_AI_settings_3.png" alt="ScepterGUITool_AI_settings_3" style="zoom:70%;" />

After setting the camera parameters according to the application scenario and deploying the algorithm model, the camera becomes an AINN camera.

The following uses the vzense prebuilt algorithm library — detecting the position of the camera box — as an example to describe how to deploy the algorithm.

Method 1: Use ScepterGUITool

The algorithm package ainn_boxDetection_Verxx_x_x_ds63.tar generated after compilation in [2.5 C/C++ Model Verification] can be directly imported into the camera using ScepterGUITool. After the import is complete, the camera automatically restarts.

Start ScepterGUITool, connect to the camera, import the algorithm package, and the camera automatically restarts.

![](assets\ScepterGUITool_AI_import_algo.png)

Method 2: Use adb

Deploy the algorithm resources to the camera's /userdata/algorithm_data/ai_common_app_install directory, then restart the camera.

```shell
# Connect to the device
$ adb connect 192.168.1.101:5555
connected to 192.168.1.101:5555

# Copy files to the device deployment directory
$ adb push /AINN_SDK/2_deploy/install/. /userdata/algorithm_data/ai_common_app_install

# Sync the filesystem
$ adb shell sync

# Restart the device
$ adb shell reboot
```

After deployment is complete, please further use ScepterSDK to view the algorithm results.

ScepterSDK download link:

https://github.com/ScepterSW/ScepterSDK

You can download the corresponding development kit in the following way:

Open the download link, click Code, copy the link, and git clone to obtain the develop branch.

```shell
$ git clone -b develop --single-branch https://github.com/ScepterSW/ScepterSDK.git
```
