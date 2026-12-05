# opencv_dnn操作指导

## 1、opencv_dnn程序简介

- opencv_dnn sample基于SS928V100平台开发，以zsks套件为例，opencv_dnn sample是通过USB camera采集到的图片送到人脸检测模型进行推理，将得到的结果通过HDMI，显示在外接显示屏上面。
- opencv_dnn案例，模型推理是在CPU上实现了，没有调用svp_npu的接口，都是调用opencv的接口来实现。

## 2、目录

```shell
pegasus/vendor/zsks/demo/opencv_dnn 
|── media_vdec.c         # 主要是将推理的结果在HDMI外接显示器上显示
|── media_vdec.h          
|── Makefile             # 编译脚本
|── main.cpp             # opencv_dnn sample业务代码
|── host_uvc.c           #参考海思SDK的host_uvc代码
└── host_uvc.h       
```

- 请在opencv_dnn目录下创建一个onnx的文件夹，然后访问链接下载[onnx模型](https://github.com/opencv/opencv_zoo/blob/main/models/face_detection_yunet/face_detection_yunet_2023mar.onnx)，并放入onnx目录下

![image-20251015164912907](pic/image-20251015164912907-20260428155154-2xsyked.png)

![image-20251015165024778](pic/image-20251015165024778-20260428155154-q7q5nwd.png)

## 3、系统构建与镜像烧录

* 注意：

  * 如果您不需要构建开发板系统镜像，可自行访问下方开发板系统镜像下载链接，并参考下方**镜像烧录指南**进行烧写即可，
  * 如果您想体验开发板系统的整个构建过程，可自行访问下方链接。
  * 选择感兴趣的操作系统进行体验。

  | 操作系统    | 开发板系统镜像下载链接                                       | 系统构建指南                                                 | 镜像烧录指南                                                 |
  | ----------- | ------------------------------------------------------------ | ------------------------------------------------------------ | ------------------------------------------------------------ |
  | OpenHarmony | 链接: [https://pan.baidu.com/s/1I0SQjVPaYHfwwcmy9w0FhQ](https://gitee.com/link?target=https%3A%2F%2Fpan.baidu.com%2Fs%2F1I0SQjVPaYHfwwcmy9w0FhQ) 提取码: mn7w | [《OpenHarmony系统镜像构建指南》](https://gitee.com/HiSpark/pegasus/blob/master/vendor/zsks/docs/clang/openharmony%E7%B3%BB%E7%BB%9F%E9%95%9C%E5%83%8F%E6%9E%84%E5%BB%BA/OpenHarmony%E7%B3%BB%E7%BB%9F%E9%95%9C%E5%83%8F%E6%9E%84%E5%BB%BA%E6%8C%87%E5%8D%97.md) | [《OHOS镜像烧录指南》](https://gitee.com/HiSpark/pegasus/blob/master/vendor/zsks/docs/clang/openharmony%E7%B3%BB%E7%BB%9F%E9%95%9C%E5%83%8F%E6%9E%84%E5%BB%BA/OpenHarmony%E7%B3%BB%E7%BB%9F%E9%95%9C%E5%83%8F%E6%9E%84%E5%BB%BA%E6%8C%87%E5%8D%97.md#%E6%AD%A5%E9%AA%A43%E7%83%A7%E5%BD%95%E5%9B%BA%E4%BB%B6) |
  | Ubuntu24.04 | 链接: [https://pan.baidu.com/s/1csbikvIlU4uARZ81YrhmiQ](https://gitee.com/link?target=https%3A%2F%2Fpan.baidu.com%2Fs%2F1csbikvIlU4uARZ81YrhmiQ) 提取码: e9xe | [《Ubuntu系统镜像构建指南》](https://gitee.com/HiSpark/pegasus/blob/master/vendor/zsks/docs/gcc/ubuntu%E7%B3%BB%E7%BB%9F%E9%95%9C%E5%83%8F%E6%9E%84%E5%BB%BA/ubuntu%E7%B3%BB%E7%BB%9F%E9%95%9C%E5%83%8F%E6%9E%84%E5%BB%BA%E6%8C%87%E5%8D%97.md) | [《Ubuntu镜像烧录指南》](https://gitee.com/HiSpark/pegasus/blob/master/vendor/zsks/docs/gcc/ubuntu%E7%B3%BB%E7%BB%9F%E9%95%9C%E5%83%8F%E6%9E%84%E5%BB%BA/ubuntu%E7%B3%BB%E7%BB%9F%E9%95%9C%E5%83%8F%E6%9E%84%E5%BB%BA%E6%8C%87%E5%8D%97.md#4%E7%83%A7%E5%BD%95%E7%B3%BB%E7%BB%9F%E9%95%9C%E5%83%8F) |

## 4、编译

- 如果你选择的是OpenHarmony操作系统，则执行下面的命令编译程序。

```
cd pegasus/vendor/zsks/demo/opencv_dnn

# 假设工具链的sysroot路径为~/pegasus/os/OpenHarmony/out/hispark_aifly/ipcamera_hispark_aifly_linux/sysroot，将工具链的sysroot设置到环境变量SYSROOT_PATH。
export SYSROOT_PATH=~/pegasus/os/OpenHarmony/out/hispark_aifly/ipcamera_hispark_aifly_linux/sysroot
# 检查SYSROOT_PATH配置是否生效。
echo $SYSROOT_PATH

make LLVM=1 clean && make LLVM=1
```

- 如果你选择的是Ubuntu操作系统，则执行下面的命令编译程序。

  ```
  cd pegasus/vendor/zsks/demo/opencv_dnn
  
  make LLVM=0 clean && make LLVM=0
  ```

- 在opencv_dnn/out目录下，生成一个名为main的可执行文件，如下图所示：


![image-20251231154144577](pic/image-20251231154144577-20260428155154-2v7swub.png)

## 5、拷贝可执行程序和依赖文件至开发板的mnt目录下

- 按照下方示意图连接好 电源、网线、HDMI线、USB串口线、USB camera。

![image-20260810110346101](pic/image-20260810110346101.png)

- 步骤1：参考[博客链接](https://blog.csdn.net/Wu_GuiMing/article/details/115872995?spm=1001.2014.3001.5501)中的内容，进行nfs的环境搭建
- 步骤2：将编译后生成的可执行文件、onnx模型文件、opencv库（在pegasus/vendor/opensource/opencv/lib目录下）都拷贝到Windows的nfs共享路径下

![image-20251023112328619](pic/image-20251023112328619-20260428155154-wc95wvm.png)

* 步骤3：使用串口工具连接上开发板的串口，这里我使用的是MobaXterm（自行上网下载安装）。

![image-20260810111013335](pic/image-20260810111013335.png)

- 步骤4：在开发板的终端执行下面的命令，将Windows的nfs共享路径挂载至开发板的mnt目录下
  - 注意：这里IP地址请根据你开发板 eth0 和 电脑主机连接开发板的那个网口IPV4的实际IP地址进行填写,一定要确保开发板的IP地址与主机的网线IPv4 IP地址在同一网段内，且能够互相ping通。

```
ifconfig eth0 193.168.100.100

mount -o nolock,addr=193.168.100.10 -t nfs 193.168.100.10:/d/nfs /mnt
```

![image-20251023112352692](pic/image-20251023112352692-20260428155154-c4gqzws.png)

## 6、硬件连接

- 准备一个外接显示器和HDMI数据线，将HDMI的一头接在开发板的HDMI输出口，将HDMI的另外一头接在外接显示器的HDMI输入口。

![image](pic/image-20260428151316-vwbp8qg.png)

- 将USB 摄像头接在EulerPi开发板的USB接口上。

![image](pic/image-20260428151432-6nzax2h.png)

## 7、功能验证

- 在开发板的终端执行下面的命令，运行可执行文件

```c
# 把opencv的库添加到环境变量中
export LD_LIBRARY_PATH=/mnt/demo_ohos/opencv_dnn/lib:$LD_LIBRARY_PATH

cd /mnt/demo_ohos/opencv_dnn/lib 
    
ln -s libopencv_world.so  libopencv_world.so.413

cd /mnt/demo_ohos/opencv_dnn

    
chmod +x ./out/main

./out/main  /dev/media0  -fMJPEG -s1920x1080 -Ftest.mjpg
```

- 此时，在HDMI的外接显示屏上即可出现实时码流，如下图所示：

![image](pic/image-20260428151528-smzz9s8.png)

- 如果您看到的现象和下图现象不一致，可以确认一下USB摄像头是否插入到开发板的USB口，并且在开发板的/dev目录下能够看到video0 和 video1两个设备节点。如果没有这两个设备节点，请确保镜像烧录正常。

![image-20250919151018659](pic/image-20250919151018659-20260428155154-hmsqk38.png)

- 正常情况下，我们会在外接显示屏上看到有人脸的区域被框出来，且在框框的左上角显示置信度。

![image-20250919183224310](pic/image-20250919183224310-20260428155154-m30s86i.png)

- Ctrl + C，然后回车即可关闭程序

![image-20250919151519310](pic/image-20250919151519310-20260428155154-pcw91eu.png)
