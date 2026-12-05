# fruit_identify操作指导

## 1、fruit_identify程序简介

- fruit_identify sample基于SS928V100平台开发，以zsks套件为例，fruit_identify sample是通过USB Camera，将采集到的图片送到水果检测模型中进行推理，当检测到特定水果时，会通过外接显示屏实时显示水果的种类以及执行度，并框住水果的具体位置，并通过耳机播放出此时识别到的水果类别。
- fruit_identify案例主要是使用pytorch框架，基于YoloV8网络，使用自行标注的水果数据集训练出来的水果分类模型。

## 2、目录

```shell
pegasus/vendor/zsks/demo/fruit_identify 
|── common               # 基于海思mpp/sample中的svp/common/目录下修改的代码，新增了OSD部分的内容
|── data                 # 模型文件和汉字库
|── fruit_audio          # 不同水果的音频文件
|── Makefile             # 编译脚本
|── fruit_identify.c     # fruit_identif sample业务代码
|── sample_audio.c       # 音频播放的业务代码
└── sample_audio.h       # 音频播放的头文件
```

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
cd pegasus/vendor/zsks/demo/fruit_identify

# 假设工具链的sysroot路径为~/pegasus/os/OpenHarmony/out/hispark_aifly/ipcamera_hispark_aifly_linux/sysroot，将工具链的sysroot设置到环境变量SYSROOT_PATH。
export SYSROOT_PATH=~/pegasus/os/OpenHarmony/out/hispark_aifly/ipcamera_hispark_aifly_linux/sysroot
# 检查SYSROOT_PATH配置是否生效。
echo $SYSROOT_PATH

make LLVM=1 clean && make LLVM=1
```

- 如果你选择的是Ubuntu操作系统，则执行下面的命令编译程序。

```
cd pegasus/vendor/zsks/demo/fruit_identify

make LLVM=0 clean && make LLVM=0
```

- 在fruit_identify/out目录下，生成一个名为main的 可执行文件，如下图所示：


![image-20251231154554388](pic/image-20251231154554388-20260428152157-dx4c3in.png)

## 5、拷贝可执行程序和依赖文件至开发板的mnt目录下

- 按照下方示意图连接好 电源、网线、HDMI线、USB串口线、USB camera。

![image-20260810110346101](pic/image-20260810110346101.png)

* 步骤1：参考[博客链接](https://blog.csdn.net/Wu_GuiMing/article/details/115872995?spm=1001.2014.3001.5501)中的内容，进行nfs的环境搭建

- 步骤2：将编译后生成的可执行文件、data目录（里面有模型和字库），音频文件都拷贝到Windows的nfs共享路径下

![image-20251023103700404](pic/image-20251023103700404-20260428152157-ctqedpv.png)

- 步骤3：使用串口工具连接上开发板的串口，这里我使用的是MobaXterm（自行上网下载安装）。

![image-20260810111013335](pic/image-20260810111013335.png)

- 步骤4：在开发板的终端执行下面的命令，将Windows的nfs共享路径挂载至开发板的mnt目录下
  - 注意：这里IP地址请根据你开发板 eth0 和 电脑主机连接开发板的那个网口IPV4的实际IP地址进行填写,一定要确保开发板的IP地址与主机的网线IPv4 IP地址在同一网段内，且能够互相ping通。

```
ifconfig eth0 192.168.100.100

mount -o nolock,addr=192.168.100.10 -t nfs 192.168.100.10:/d/nfs /mnt
```

![image-20251023103944837](pic/image-20251023103944837-20260428152157-t3ez4aw.png)

## 6、硬件连接

- 准备一个外接显示器和HDMI数据线，将HDMI的一头接在开发板的HDMI输出口，将HDMI的另外一头接在外接显示器的HDMI输入口。

![image](pic/image-20260428151316-vwbp8qg.png)

- 将USB 摄像头接在zsks开发板的USB接口上并接入小音响。

![image](pic/image-20260428154826-pxmtckc.png)

## 7、功能验证

- 在开发板的终端执行下面的命令，运行可执行文件

```
cd /mnt/nfs/demo_ohos/fruit_identify

chmod +x ./out/main

./out/main
```

- 此时，在HDMI的外接显示屏上即可出现实时码流，如下图所示：

![image](pic/image-20260428151528-smzz9s8.png)

- 如果您看到的现象和下图现象不一致，可以确认一下USB摄像头是否插入到开发板的USB口，并且在开发板的/dev目录下能够看到video0 和 video1两个设备节点。如果没有这两个设备节点，请确保镜像烧录正常。

![image-20250919151018659](pic/image-20250919151018659-20260428152158-0fgo666.png)

- 正常情况下，我们会在外接显示屏上看到有水果的区域被框出来。且在框框的左上角显示水果的种类和置信度，并且你可以在开发板上面接上音响，可以听到检测到的水果的具体语音播报。

![image-20250919180706355](pic/image-20250919180706355-20260428152158-e023cz8.png)

- 敲两下回车即可关闭程序

![image-20250919151519310](pic/image-20250919151519310-20260428152158-fzyt1c4.png)

## 8、模型训练和量化

* 关于水果识别的模型可以参考[《Yolov8训练部署指南》](https://gitee.com/zsks_3403/docs/blob/master/%E6%A8%A1%E5%9E%8B%E8%AE%AD%E7%BB%83%E9%83%A8%E7%BD%B2/Yolov8%E8%AE%AD%E7%BB%83%E9%83%A8%E7%BD%B2%E6%8C%87%E5%8D%97.md)进行操作。

