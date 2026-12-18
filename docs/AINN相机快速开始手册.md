# AINN相机快速开始手册

## 1 简介

Vzense TOF系列相机，部分型号已经可以开放算力，通过融合先进的ToF和RGB传感器技术，提供一系列高质量的图像数据，包括深度图、灰度图、彩色图像、点云以及精确配准的图像，可以满足多样化的机器视觉需求。该平台集成了高效的四核ARM Cortex-A53处理器和强大的3.0Tops NPU，能够运行主流的深度学习算法，并实现本地化部署。

这类相机可以简化客户开发，使开发者能够快速部署和验证自己的机器视觉模型。显著地降低硬件选择、驱动程序配置和软件开发的复杂性，把用户从繁琐的技术细节中释放出来，让其能够专注于产品的创新和开发，加速从原型到市场的转变。

### 1.1 软件架构

AINN类相机与标准相机的主要区别在于增加了**AI算法模块**，开放基于网络的ADB、SSH、SFTP调试功能，方便开发者开发调试，快速实现AI算法的边缘部署。

![vs](assets/vs_AINN.png)

**功能对比：**

| 功能                | 标准相机 | AINN相机 |
| ------------------- | -------- | -------- |
| Depth Sensor        | ✔        | ✔        |
| Color Sensor        | ✔        | ✔        |
| Depth Color Mapping | ✔        | ✔        |
| Gigabit Ethernet    | ✔        | ✔        |
| ScepterSDK          | ✔        | ✔        |
| ScepterGUITool      | ✔        | ✔        |
| NPU                 | ❌        | ✔        |
| ADB                 | ❌        | ✔        |
| SSH                 | ❌        | ✔        |
| SFTP                | ❌        | ✔        |

## 2 开发流程

AINN相机支持大部分常见的深度学习算法，方便开发者将现有模型直接进行转换后进行使用。

经过验证的算法模型如下：

| 模型   | 代码库                                           | 场景     |
| ------ | ------------------------------------------------ | -------- |
| yolov5 | https://github.com/airockchip/yolov5             | 目标检测 |
| yolov8 | https://github.com/airockchip/ultralytics_yolov8 | 目标检测 |
| TBC    | TBC                                              | TBC      |

使用AINN相机进行视觉项目的开发流程如下：

![process](assets/process.png)

**模型准备：**

准备onnx模型和一定数量的训练图片。

**环境搭建：**

搭建Python和C/C++开发环境。

**模型转换：**

把onnx格式模型转换为rknn格式模型。

**模型验证：**

使用Python和C/C++测试程序，使用图片验证rknn模型。

**模型部署：**

把rknn模型部署到相机中。



下面以vzense预制算法库为例，对开发流程进行说明。

### 2.1 模型准备

把在PC上测试验证通过的模型导出为onnx格式，并从训练数据集中抽取一定数量的有代表性的图片组成量化数据集。

- onnx模型文件，例如：vzense_box.onnx。

- 100~500张训练图片（无需标注文件）

> 目前AINN_SDK包暂时只支持onnx格式的模型转换功能，其他格式模型请联系FAE。

### 2.2 开发环境搭建

开发环境需要在Linux环境下搭建，推荐使用Ubuntu22.04 LTS操作系统。

搭建开发环境包含以下部分：

- 调试工具部分：安装ADB，SSH，SFTP等工具以依赖，用于开发的调试与数据传输。

- Python部分：搭建Python开发环境，用于模型的转换和验证。

- C/C++部分：搭建C/C++编译环境，用于算法库的交叉编译与测试。

> 开发环境的搭建步骤较为繁琐，为了方便用户使用，我们已经打包了开发环境到Docker镜像中，用户可以使用该镜像，创建容器即可直接开发。
>
> 具体使用可参考本章节【2.2.2 Docker镜像】

#### **2.2.1 下载开发包**

开发包代码库地址：

https://github.com/ScepterSW/AINN_SDK

开发包结构：

```
├── AINN_SDK
│   ├── 0_environments
│   │   └── readme.txt
│   ├── 1_model_convert
│   │   ├── datasets
│   │   │   ├── custom
│   │   │   ├── vzense_box
│   │   │   └── yolo
│   │   └── python
│   │   │   ├── py_utils
│   │   │   ├── vzense_box
│   │   │   └── yolov5
│   │   │   └── yolov8
│   ├── 2_deploy
│   │   ├── algLib
│   │   ├── build.conf
│   │   ├── build.sh
│   │   ├── CMakeLists.txt
│   │   └── algLib_test_example
│   ├── docs
│   │   ├── assets
│   │   ├── AI Lib编程指南.pdf
│   │   └── AINN相机快速开始手册.pdf
```


- 0_environments：搭建开发环境所需的资源文件

  - readme.txt：资源文件下载地址。
  
- 1_model_convert：模型转换时用到的脚本、资源
  
  - datasets：对加载的浮点模型进行量化时，用到的数据集
  - python/py_utils：模型转换中使用的通用Python脚本
  - python/vzense_box：基于yolov5s的单类（相机包装盒）目标检测模型转换示例
  - python/yolov5：yolov5模型转换示例
  - python/yolov8：yolov8模型转换示例
  
- 2_deploy：C/C++算法模块和离线测试例程源码
  
  - algLib：C/C++算法模块例程源码
  
  - build.conf：编译脚本的配置文件
  
  - build.sh：编译脚本
  
  - CMakeLists.txt：构建algLib和algLib_test_example的配置文件
  
  - algLib_test_example：检测相机包装盒的离线测试程序源码
- docs：说明文档

#### **2.2.2 Docker镜像**

搭建环境步骤较为繁琐，安装不适合的版本会导致开发环境无法使用。建议下载打包好的开发环境Docker镜像，然后创建容器即可直接开发。Docker镜像里已经包含所有AINN开发所需要的调试工具、Python开发包、C/C++编译工具链等，安装方法也比较简单，请参考如下步骤：

1. 安装Docker

   请根据Docker官网，安装Docker：https://docs.docker.com/install/linux/docker-ce/ubuntu/

   > 不同宿主机如Ubuntu、WSL2等安装Docker有所区别，请根据自身情况选择合适的安装方式。

2. 下载镜像

   下载地址：https://sourceforge.net/projects/ainn-sdk/files/Environments/，镜像压缩包命名格式：ainn_development_environment_docker_v[xxxx].tar.gz，选择最新版本镜像压缩包下载，然后导入镜像。
   
   下面是一个示例：
   
   ```shell
   #导入镜像
   $ sudo docker load -i ainn_development_environment_docker_v26.08.1.tar.gz
   a2d980ec35a2: Loading layer [==================================>] 4.608kB/4.608kB
   Loaded image: vzense/ainn:26.08.1
   
   #查看镜像
   $ sudo docker images
   REPOSITORY       TAG        IMAGE ID       CREATED         SIZE
   vzense/ainn     26.08.1    92b2b404b3c4   5 hours ago     5.75GB
   ```
   
3. 创建并进入容器，下面是一个示例：

   ```shell
   #docker run：启动一个新容器
   #-itd：i：交互模式；t：分配一个伪终端；d：后台运行
   #-v <user path>/AINN_SDK:/AINN_SDK：-v：用于挂载卷，即将宿主机的文件系统目录挂载到容器内；<user path>/AINN_SDK:/AINN_SDK：代表解压后的AINN_SDK开发包被挂载到容器的/AINN_SDK目录。这样在容器内对/AINN_SDK目录的修改都会反映到宿主机<user path>/AINN_SDK目录，反之亦然。
   #--net=host：指定容器网络模式为host模式
   #--name ainn-26.08.1：指定新建容器的名称为ainn-26.08.1。
   #vzense/ainn:26.08.1：创建容器时所使用的镜像。
   #/bin/bash：指定容器启动后要执行的命令。这样容器启动后，开发者可以获得一个可以与之交互的命令行界面。
   $ sudo docker run -itd -v <user path>/AINN_SDK:/AINN_SDK --net=host --name ainn-26.08.1 vzense/ainn:26.08.1 /bin/bash
   
   #登录创建的容器ainn-26.08.1
   $ sudo docker exec -it ainn-26.08.1 /bin/bash
   ```

#### **2.2.3 调试工具**

相机支持ADB，SSH/SFTP调试工具，用户可以通过它们在相机上执行命令，在相机与PC之间传输文件。

ADB的功能等价SSH/SFTP的功能，用户开发时根据自己习惯，选择自己适合的工具。

说明：相机端ADB默认关闭，如需使用，请通过SSH登录后，执行/usr/bin/adb_server_start 

> 使用Docker镜像的用户，镜像已经包含此工具，无需再自行安装，可跳过此部分。



**ADB使用简介**：

以下使用Ubuntu22.04系统为例，介绍ADB的常用命令。

```shell
#安装adb
$ sudo apt install adb

#连接设备，设备默认IP地址为192.168.1.101
$ adb connect 192.168.1.101:5555

#查看已经连接设备
$ adb devices

#从宿主机向AINN相机拷贝文件， adb push <local file>  <device path>
$ adb push ./install/* /userdata/algorithm_data/ai_common_app_install

#从AINN相机向宿主机拷贝文件，adb pull <device file>  <local path>
$ adb pull /userdata/algorithm_data/ai_common_app_install/ALG.txt ./

#登录设备后台
#当只连接了一个设备时
$ adb shell
#当连接了多个设备，使用 -s ip指定设备
$ adb -s 192.168.1.101 shell

#退出后退出后台
root@rv1126b-buildroot:~# exit
```



**SSH/SFTP使用简介：**

AINN相机支持通过局域网的SSH/SFTP访问，以此后台命令执行与文件传输。 

SSH/SFTP 登录使用用户名和密码如下：

```
用户名：root
密码：:RGBDVideo
```

以下使用Ubuntu22.04系统为例，介绍SSH/SFTP的使用。

```shell
#安装SSH
$ sudo apt install openssh-server

#登录SSH
$ ssh root@192.168.1.101
root@192.168.1.101's password: 
root@rv1126b-buildroot:~#

#退出后台
root@rv1126b-buildroot:~# exit
Connection to 192.168.1.101 closed.

#登录SFTP
$ sftp root@192.168.1.101
root@192.168.1.101's password: 
Connected to 192.168.1.101.
sftp> 

#从宿主机向AINN相机拷贝文件，put -r <local file >  <device path>
sftp> put -r /AINN_SDK/2_deploy/install/* /userdata/algorithm_data/ai_common_app_install

#从AINN相机向宿主机拷贝文件，get -r <device file>  <local path>
sftp> get -r /userdata/algorithm_data/ai_common_app_install/* /AINN_SDK/2_deploy/install/

#退出SFTP
sftp> exit
```

> AINN相机也支持图形化SSH/SFTP工具，可根据个人使用习惯选择。



#### **2.2.4 Python环境搭建**

Python开发环境，搭建所需工具较多，并且需要联网下载，主要用于模型的转换和验证。安装步骤如下：

> 使用Docker镜像的用户，镜像已经包含所有开发包与库，无需再自行安装，可跳过此部分。 
>

1. 安装Python3.10与pip3

   因为工具版本依赖，必须使用Python v3.10。

   ```shell
   # 配置清华大学 apt 源（适用于 Ubuntu 22.04 Jammy）
   $ sudo sed -i 's@//.*archive.ubuntu.com@//mirrors.tuna.tsinghua.edu.cn@' /etc/apt/sources.list && sudo sed -i 's@//.*security.ubuntu.com@//mirrors.tuna.tsinghua.edu.cn@' /etc/apt/sources.list
   
   #安装python3.10
   $ sudo apt update
   $ sudo apt install python3.10 python3.10-dev python3.10-distutils -y
   
   #安装pip3
   $ sudo apt install python3-pip
   
   #安装opencv依赖包
   $ sudo apt install libgl1-mesa-glx
   $ sudo apt install libglib2.0-0
   ```
   
2. 安装Python依赖

   ```shell
   $ pip3 install torch==1.11.0+ -f https://download.pytorch.org/whl/torch_stable.html
   $ pip3 install onnx==1.17.0
   $ pip3 install onnxruntime==1.19.2 -i https://pypi.tuna.tsinghua.edu.cn/simple
   ```

3. 下载安装RKNN-Toolkit安装包。下载地址：https://sourceforge.net/projects/ainn-sdk/files/Environments/，RKNN-Toolkit安装包命名格式：rknn_toolkit-[xxxx]-cp[xx]-cp[xx]-[platform].whl，请选择最新版本下载。

   ```shell
   #下载rknn_toolkit安装包后，使用pip安装
   $ pip3 install <user path>/rknn_toolkit2-2.3.2-cp310-cp310-manylinux_2_17_x86_64.manylinux2014_x86_64.whl
   ```

   检查RKNN-Toolkit是否安装成功。如果import RKNN成功，则安装成功；反之，则不成功。

   ```shell
   # 检查RKNN-Toolkit是否安装成功
   $ python3
   Python 3.10.12 (main, Mar  3 2026, 11:56:32) [GCC 11.4.0] on linux
   Type "help", "copyright", "credits" or "license" for more information.
   >>> from rknn.api import RKNN
   >>>   
   >>>exit()
   # 创建python软链接
   $ which python3
   /usr/bin/python3
   $ sudo ln -s /usr/bin/python3 /usr/local/bin/python
   $ python
   Python 3.10.12 (main, Mar  3 2026, 11:56:32) [GCC 11.4.0] on linux
   Type "help", "copyright", "credits" or "license" for more information.
   ```



#### **2.2.5 C/C++环境搭建**

C/C++编译环境，用于C++算法库的交叉编译与测试，需要安装cmake，并拷贝配置交叉编译工具链。

> 使用Docker镜像的用户，镜像已经包含全部，无需再自行安装，可跳过此部分。

**安装cmake：**

```shell
$ sudo apt install cmake -y
```

**配置交叉编译工具链：**

下载地址：https://sourceforge.net/projects/ainn-sdk/files/Environments/，交叉编译工具链压缩包命名格式：ainn_cross_precompiler_v[xxxx].tar.gz，选择最新版本下载，并解压到AINN_SDK/0_environments文件夹中。

```shell
#下载的交叉编译工具链复制到AINN_SDK/0_environments目录下
$ cp ainn_cross_precompiler_v26.05.1.tar.gz <user path>/AINN_SDK/0_environments

#进入AINN_SDK/0_environments目录
$ cd <user path>/AINN_SDK/0_environments

#解压交叉编译工具链
$ tar -xzvf ainn_cross_precompiler_v26.05.1.tar.gz 
```

【2.5 C/C++模型验证】中需要在build.conf中配置交叉编译工具目录。



### 2.3 模型转换

模型转换是把训练导出的onnx模型，转换成可在NPU上运行的rknn模型。其中比较重要的过程包括模型参数量化和模型预编译。

![model_convert](assets/model_convert.png)

**模型量化**

模型量化是把模型的权重参数由浮点数转换为整形，降低部署时对存储空间的占用，并获得更快的推理速度。模型量化时需要使用量化数据集，来计算推理结果所需要的量化参数。因此数据集里的数据最好是从训练集或验证集中取一个有代表性的子集，建议数量在100~500张之间。

**预编译**

在模型部署之前，把普通的RKNN模型加载到设备端NPU，根据网络结构构建一个运行时的图，接着转成能在NPU上运行的指令，然后把生成的内容序列化后保存到一个rknn文件中。这一过程就叫做模型预编译，保存的文件就是rknn预编译模型。使用预编译的模型在设备上部署时，可以大大降低NPU加载模型的时间，让模型初始化时间降到1秒以内。

以vzense预制的相机包装盒目标检测模型为例，参考操作步骤如下：

1. 将【2.1模型准备】准备的模型复制到AINN_SDK/1_model_convert/python/vzense_box/model目录下。

   ```shell
   $ ls AINN_SDK/1_model_convert/python/vzense_box/model
   vzense_box.onnx
   ```
   
2. 将【2.1模型准备】准备的量化数据集复制到AINN_SDK/1_model_convert/datasets/vzense_box目录下，并整理图片名称到AINN_SDK/1_model_convert/datasets/vzense_box/vzense_box.txt。

3. 修改AINN_SDK/1_model_convert/python/vzense_box/convert.py文件中的配置项。

   
   convert.py文件中的配置项说明如下：
   
   | 配置参数            | 说明                                       |
   | ------------------- | ------------------------------------------ |
   | MODEL_FILE_PATH     | 要转换的模型文件的路径。                   |
   | DATASET_CONFIG_PATH | 转换模型时，需要用到的量化数据的配置文件。 |
   | OUT_PATH            | 模型转换结果的输出路径                     |


4. 执行脚本进行模型转换

   > 为降低相机基础负载，提升转换效率，请使用ScepterGUITool提前把相机的Stream状态设置为OFF。

   ```shell
   #执行脚本，转换模型，python <user path>/AINN_SDK/1_model_convert/python/vzense_box/convert.py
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
   
5. 当转换脚本正确执行完毕后，可以在路径：AINN_SDK/1_model_convert/python/vzense_box/out下找到转换成功的模型文件。

   ```shell
   $ ls AINN_SDK/1_model_convert/python/vzense_box/out
   vzense_box.rknn
   ```
   

### 2.4 Python模型验证

模型验证是使用Python脚本，利用图片测试rknn模型，观察模型的初始化、预测效果是否符合预期。

以vzense预制的相机包装盒目标检测模型为例，参考操作步骤如下：

> 假定已经完成步骤【2.3模型转换】，生成了vzense_box.rknn。

1. 修改AINN_SDK/1_model_convert/python/vzense_box/test.py文件中的配置项。

   
   test.py文件中的配置项说明如下：
   
   | 配置参数        | 说明                                                    |
   | --------------- | ------------------------------------------------------- |
   | MODEL_FILE_PATH | 测试用的rknn模型文件的路径。                            |
   | TEST_IMAGE_PATH | 测试用的图片。                                          |
   | OUT_PATH        | 检测结果输出的路径。                                    |
   | DEVICE_IP       | 测试rknn模型时连接的设备的IP地址。默认是192.168.1.101。 |
   
2. 使用adb connect连接设备，并执行脚本进行模型验证。

   > 为降低相机基础负载，提升验证效率，请使用ScepterGUITool提前把相机的Stream状态设置为OFF。

   ```shell
   #连接设备
   $ adb connect 192.168.1.101:5555
   connected to 192.168.1.101:5555
   
   #python <user path>/AINN_SDK/1_model_convert/python/vzense_box/test.py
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
   
3. 模型验证成功后，结果保存在AINN_SDK/1_model_convert/python/vzense_box/out目录下。
   
   本例的结果文件为AINN_SDK/1_model_convert/python/vzense_box/out/Color.jpg，其效果如下图：
   
   <img src="assets/Color.jpg" alt="Color" style="zoom:80%;" />
   
   

### 2.5 C/C++模型验证

C/C++模型验证可以测试模型在C/C++语言下的检测效果，而且可以把模型检测结果与深度图相结合，使用离线数据，对整个算法流程进行完整测试。

C/C++测试代码在AINN_SDK/2_deploy目录下，需要先编译后，才能在设备上运行测试。

以vzense预制的相机包装盒目标检测模型为例，参考操作步骤如下：

1. 将【2.3模型转换】生成的rknn模型复制到AINN_SDK/2_deploy/algLib_test_example/model目录下。

   ```shell
   $ ls AINN_SDK/2_deploy/algLib_test_example/model
   vzense_box.rknn
   ```
   
2. 测试图片复制到AINN_SDK/2_deploy/algLib_test_example/testdata目录下。

   ```shell
   #Color.jpg：彩色图像，用于测试模型识别效果
   #DepthImgToColorSensor.png：与测试图像对齐的深度图像，用于计算被检测到的包装盒的三维位置
   $ls AINN_SDK/2_deploy/algLib_test_example/testdata
   Color.jpg  DepthImgToColorSensor.png
   ```
   
3. 修改编译配置文件AINN_SDK/2_deploy/build.conf。

   
   build.conf包含了构建C/C++测试程序时需要用到资源，其配置项说明如下表。开发者需要根据自己的需求修改配置文件。
   
   | 配置参数            | 说明                                                         |
   | :------------------ | ------------------------------------------------------------ |
   | CROSS_COMPILER_PATH | 交叉编译工具链目录。<br>使用Docker环境的用户，无须修改配置。<br/>非Docker用户，请根据【2.2.3调试工具】中交叉编译工具的解压路径修改配置。 |
   | CAMERA_TYPE         | 支持的相机类型。可以填写：ds63，nyx320等集成rv1126b算力平台的相机。 |
   | MODEL_TYPE          | 支持的测试模型类型。可以填写：yolov5、yolov8、vzense_box     |
   | MODEL_FILE_PATH     | 模型文件路径。可以填写：./algLib_test_example/model/custom.rknn |
   | TEST_IMAGE_PATH     | 测试图片目录。可以填写：./algLib_test_example/testdata       |
   | BUILD_ALGLIB        | 算法库是否构建选项。可以填写：0/1，0：不构建；1：构建。      |
   | BUILD_LIBTEST       | 算法库测试程序是否构建选项。可以填写：0/1，0：不构建；1：构建。 |
   
4. 使用./build.sh脚本编译算法库和离线测试程序，假设使用DS63相机，编译完成后，测试用的所有资源被复制到AINN_SDK/2_deploy/install目录下。在AINN_SDK/2_deploy目录下，还会生成一个算法包ainn_boxDetection_Verxx_x_x_ds63.tar，当测试算法库没问题以后，才需要将该算法包导入相机。

   ```shell
   #Docker环境下的示例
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
   
   
   install目录下文件说明：
   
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
   
   
   - **algLib_test_example：**离线测试程序，可以输出检测到的包装盒的检测框和三维坐标。
   - **bin/ai_common_app：**通用AI算法程序。
   - **config/algLib_test_example.json：**离线测试程序的配置文件，主要配置了测试图像路径、测试图像对应的相机镜头内外参。
   - **config/config.json：**通用AI算法参数，主要配置了算法使能、工作模式、算法需要的输入图像类型以及开机是否开流。
   - **lib/libalg.so：**算法动态库。
   - **model/test.rknn：**检测包装盒的模型，即步骤1复制的模型，在复制时被重命名为test.rknn。
   - **testdata：**测试图片。
   
   其中，config.json可配置的完整内容如下：
   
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
   
5. 把install目录下文件复制到设备的**/userdata/algorithm_data/ai_common_app_install**目录下，并进行测试。

   ```
   #连接设备
   $ adb connect 192.168.1.101:5555
   connected to 192.168.1.101:5555
   
   #在设备上创建测试目录 
   $ adb shell mkdir /userdata/algorithm_data/ai_common_app_install
   
   $ adb push /AINN_SDK/2_deploy/install/. /userdata/algorithm_data/ai_common_app_install
   ```
   
   在设备端执行测试程序。
   
   ```shell
   #访问设备shell。如果连接了多个adb设备，请使用adb -s ip:5555 shell指定设备（例：adb -s 192.168.1.101:5555 shell）。
   $ adb shell
   
   #定位到/userdata/algorithm_data/ai_common_app_install目录，并查看文件目录
   $ cd /userdata/algorithm_data/ai_common_app_install
   
   #测试algLib_test_example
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
   

​		测试成功之后，可以在相机的/userdata/algorithm_data/ai_common_app_install目录下，找到模型的检测结果result.png。

6. 在PC端使用adb pull 获取测试结果图片result.png，并查看。

   ```shell
   $ adb pull /userdata/algorithm_data/ai_common_app_install/result.png ./
   ```
   
   <img src="assets/result.png" alt="result" style="zoom: 100%;" />
   
7. 需要开发自定义AI Lib库的用户，请参考文档《AI Lib编程指南.pdf》。

   


### 2.6 模型部署

/userdata/algorithm_data/ai_common_app_install是开放给用户部署算法资源的目录。用户可以把自己开发的算法库、模型文件、配置文件、日志文件等存储在这里，便于集中管理。并且在后续升级固件时，升级工具不会对此目录进行修改。典型的/userdata/algorithm_data/ai_common_app_install目录结构如下：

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

下表是对/userdata/algorithm_data/ai_common_app_install目录下各文件的解释：

| 文件名            | 说明                                                         |
| ----------------- | ------------------------------------------------------------ |
| **bin/ai_common_app** | 通用AI app。**目录结构和文件名必须为bin/ai_common_app**，否则App会无法启动，导致无法调用算法。此文件无需改动。 |
| **lib/libalg.so** | 算法库文件。**目录结构和文件名必须为lib/libalg.so**，否则App会因找不到算法库而无法调用算法。 |
| model/test.rknn   | 算法库依赖的模型文件。建议模型文件放在/userdata/algorithm_data/ai_common_app_install/model目录下。 |
| config/config.json | 算法库依赖的配置文件。**目录结构和文件名必须为config/config.json**，否则App会因找不到配置文件而无法读取和写入**算法配置参数**。 |
| ALG.txt           | 算法库产生的日志文件。建议对文件的大小做限制，防止日志不断增长导致存储耗尽。 |

用户把算法部署到相机后，可以在PC上使用ScepterSDK查看算法结果。

开发者部署和验证自己的机器视觉模型前，可能需要根据自己的应用场景，调整相机的帧率、图像分辨率、滤波参数等，此时就是标准相机调整参数，可以使用ScepterGUITool设置相机参数。

启动ScepterGUITool，连接相机后，设置相机相关参数，相机参数只需要导入一次即可。

<img src="assets/ScepterGUITool_AI_settings_3.png" alt="ScepterGUITool_AI_settings_3" style="zoom:70%;" />

根据应用场景设置好相机参数，部署好算法模型后，相机变为AINN相机。

下面以vzense预制的算法库：检测相机包装盒的位置为例，介绍如何部署算法。

方法一： 使用ScepterGUITool

【2.5 C/C++模型验证】中编译后生成的算法包ainn_boxDetection_Verxx_x_x_ds63.tar，可以使用ScepterGUITool直接导入相机，导入完成后，相机自动重启。

启动ScepterGUITool，连接相机后，导入算法包，相机自动重启。

![](assets\ScepterGUITool_AI_import_algo.png)

方法二： 使用adb

把算法资源部署到相机的/userdata/algorithm_data/ai_common_app_install目录下，然后重启相机。

```shell
#连接设备
$ adb connect 192.168.1.101:5555
connected to 192.168.1.101:5555

#拷贝文件到设备部署目录
$ adb push /AINN_SDK/2_deploy/install/. /userdata/algorithm_data/ai_common_app_install

#同步文件系统
$ adb shell sync

#重启设备
$ adb shell reboot
```

部署完成后，请进一步使用ScepterSDK查看算法结果。

ScepterSDK 下载链接：

https://github.com/ScepterSW/ScepterSDK

您可以通过以下方式下载相应开发包：

打开下载链接，点击 Code，复制链接，git clone获取develop分支。

```shell
$ git clone -b develop --single-branch https://github.com/ScepterSW/ScepterSDK.git
```

