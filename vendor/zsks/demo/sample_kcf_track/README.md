# sample_kcf_track操作指导

## 1、sample_kcf_track程序简介

- sample_kcf_track 基于SS928V100平台开发，以zsks套件为例，sample_kcf_track 基于KCF+Track模型，通过USB Camera，将采集到的图片送到KCF+trak模型，实现对目标的实时跟踪效果。

## 2、目录

```shell
pegasus/vendor/zsks/demo/sample_kcf_track 
|── main.c               # sample_kcf_track的主入口
|── Makefile             # 编译脚本
|── sample_kcf_track.c   # sample_kcf_track业务代码
|── sample_kcf_track.h   # sample_kcf_track业务代码头文件
|── sample_svp_npu_process.c   # 调用SVP_NPU的业务代码
└── sample_svp_npu_process.c   # 调用SVP_NPU的头文件
```

- 根据外接显示屏的输出参数进行配置，比如说我的外接显示屏的输出是1080P60，如果smp/a55_linux/mpp/sample/svp/common/sample_common_svp.c sample_common_svp_get_def_vo_cfg函数的intf_sync为OT_VO_OUT_1080P30，则需要把他修改为OT_VO_OUT_1080P60。

![image-20251023102053075](pic/image-20251023102053075-20260428161927-d21q774.png)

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
cd pegasus/vendor/zsks/demo/sample_kcf_track

# 假设工具链的sysroot路径为~/pegasus/os/OpenHarmony/out/hispark_aifly/ipcamera_hispark_aifly_linux/sysroot，将工具链的sysroot设置到环境变量SYSROOT_PATH。
export SYSROOT_PATH=~/pegasus/os/OpenHarmony/out/hispark_aifly/ipcamera_hispark_aifly_linux/sysroot
# 检查SYSROOT_PATH配置是否生效。
echo $SYSROOT_PATH

make LLVM=1 clean && make LLVM=1
```

* 如果你选择的是Ubuntu操作系统，则执行下面的命令编译程序。

```
cd pegasus/vendor/zsks/demo/sample_kcf_track

make LLVM=0 clean && make LLVM=0
```

- 在sample_kcf_track/out目录下，生成一个名为main的可执行文件，如下图所示：

![image-20251231155047164](pic/image-20251231155047164-20260428161927-2vpal5n.png)

## 5、拷贝可执行程序和依赖文件至开发板的mnt目录下

- 按照下方示意图连接好 电源、网线、HDMI线、USB串口线、USB camera。

![image-20260810110346101](pic/image-20260810110346101.png)

- 步骤1：参考[博客链接](https://blog.csdn.net/Wu_GuiMing/article/details/115872995?spm=1001.2014.3001.5501)中的内容，进行nfs的环境搭建
- 步骤2：将编译后生成的可执行文件main，拷贝到Windows的nfs共享路径下

![image-20251023100536744](pic/image-20251023100536744-20260428161927-obhzwi3.png)

- 步骤3：使用串口工具连接上开发板的串口，这里我使用的是MobaXterm（自行上网下载安装）。

![image-20260810111013335](pic/image-20260810111013335.png)

* 步骤4：在开发板的终端执行下面的命令，将Windows的nfs共享路径挂载至开发板的mnt目录下
  - 注意：这里IP地址请根据你开发板 eth0 和 电脑主机连接开发板的那个网口IPV4的实际IP地址进行填写,一定要确保开发板的IP地址与主机的网线IPv4 IP地址在同一网段内，且能够互相ping通。

```
ifconfig eth0 192.168.100.100

mount -o nolock,addr=192.168.100.10 -t nfs 192.168.100.10:/d/nfs /mnt
```

![image-20251023114345977](pic/image-20251023114345977-20260428161927-0qsjs9b.png)

## 6、硬件连接

- 准备一个外接显示器和HDMI数据线，将HDMI的一头接在开发板的HDMI输出口，将HDMI的另外一头接在外接显示器的HDMI输入口。

![image](pic/image-20260428151316-vwbp8qg.png)

- 将USB 摄像头接在EulerPi开发板的USB接口上。

![image](pic/image-20260428151432-6nzax2h.png)

## 7、功能验证

- 在开发板的终端执行下面的命令，运行可执行文件

```
cd /mnt/demo_ohos/sample_kcf_track

chmod +x ./out/main

./out/main
```

- 此时，在HDMI的外接显示屏上即可出现实时码流，如下图所示：

![image](pic/image-20260428151528-smzz9s8.png)

- 如果您看到的现象和下图现象不一致，可以确认一下USB摄像头是否插入到开发板的USB口，并且在开发板的/dev目录下能够看到video0 和 video1两个设备节点。如果没有这两个设备节点，请确保镜像烧录正常。

![image-20250919151018659](pic/image-20250919151018659-20260428161927-3a6jf82.png)

- 正常情况下，我们会在外接显示屏上看到USB Camera采集到的画面。
- 步骤1：按下键盘的空格键，会在屏幕的正中间显示一个红色的框框。

![image-20250919192349341](pic/image-20250919192349341-20260428161927-l59wdc6.png)

- 步骤2：把需要跟踪的目标放在红色框框内，然后再按一下空格键，此时红色框会变绿，如果没有变，可以重复一次。
- 步骤3：移动需要跟踪的目标，绿色框会跟着目标一起移动。

![image-20250919192115350](pic/image-20250919192137187-20260428161927-a7x5l9e.png)

- 当目标不在sensor视野范围内，绿框会变成黄色。

![image-20250919192243361](pic/image-20250919192243361-20260428161927-2lao60j.png)

- 输入Q键，即可关闭程序

![image-20250919151519310](pic/image-20250919151519310-20260428161927-uton0wg.png)
