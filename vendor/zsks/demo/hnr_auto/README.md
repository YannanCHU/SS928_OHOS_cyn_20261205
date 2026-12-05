# hnr_auto操作指导

## 1、hnr_auto程序简介

- hnr_auto 基于SS928V100平台开发，以zsks套件为例，hnr_auto 是基于海思的hnr案例，实现夜间超微光的功能，当外接ISO到达一定阈值是，自动切换到hnr模型，使得在黑暗条件下也能清楚看到画面。

## 2、目录

```shell
pegasus/vendor/zsks/demo/hnr_auto 
|── Makefile             # 编译脚本
|── readme.txt           # hnr的操作说明
└──hnr_auto.c            # hnr_auto业务代码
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

- 步骤0：使能HNR，把smp/a55_linux/mpp/sample/common/sdk_module_init.h头文件中的宏定义INIT_PQP修改为1； **（如果是其他案例，请一定要把这个宏还原为0）**

![image-20260104143723083](pic/image-20260104143723083-20260428153445-l23g8yt.png)

- 如果你选择的是OpenHarmony操作系统，则执行下面的命令编译程序。

  ```
  cd pegasus/vendor/zsks/demo/hnr_auto/
  
  # 假设工具链的sysroot路径为~/pegasus/os/OpenHarmony/out/hispark_aifly/ipcamera_hispark_aifly_linux/sysroot，将工具链的sysroot设置到环境变量SYSROOT_PATH。
  export SYSROOT_PATH=~/pegasus/os/OpenHarmony/out/hispark_aifly/ipcamera_hispark_aifly_linux/sysroot
  # 检查SYSROOT_PATH配置是否生效。
  echo $SYSROOT_PATH
  
  make LLVM=1 clean && make LLVM=1
  ```

- 如果你选择的是Ubuntu操作系统，则执行下面的命令编译程序。

```
cd pegasus/vendor/zsks/demo/hnr_auto

make LLVM=0 clean && make LLVM=0
```

 - 在hnr_auto/out目录下，生成一个名为main的 可执行文件，如下图所示：

  ![image-20251231154851283](pic/image-20251231154851283-20260428153445-n3azwb3.png)

## 5、拷贝可执行程序和依赖文件至开发板的mnt目录下

- 按照下方示意图连接好 电源、网线、HDMI线、USB串口线、USB camera。

![image-20260810110346101](pic/image-20260810110346101.png)

- 步骤1：参考[博客链接](https://blog.csdn.net/Wu_GuiMing/article/details/115872995?spm=1001.2014.3001.5501)中的内容，进行nfs的环境搭建
- 步骤2：将编译后生成的可执行文件main和资源文件data，拷贝到Windows的nfs共享路径下

![image-20251030144417819](pic/image-20251030144417819-20260428153445-jt5f58c.png)

- 步骤3：使用串口工具连接上开发板的串口，这里我使用的是MobaXterm（自行上网下载安装）。

![image-20260810111013335](pic/image-20260810111013335.png)

- 步骤4：在开发板的终端执行下面的命令，将Windows的nfs共享路径挂载至开发板的mnt目录下
  - 注意：这里IP地址请根据你开发板 eth0 和 电脑主机连接开发板的那个网口IPV4的实际IP地址进行填写,一定要确保开发板的IP地址与主机的网线IPv4 IP地址在同一网段内，且能够互相ping通。

```
ifconfig eth0 192.168.100.100

mount -o nolock,addr=192.168.100.10 -t nfs 192.168.100.10:/d/nfs /mnt
```

![image-20251030150312214](pic/image-20251030150312214-20260428153445-g0j4h6x.png)

## 6、硬件连接

- 准备一个外接显示器和HDMI数据线，将HDMI的一头接在开发板的HDMI输出口，将HDMI的另外一头接在外接显示器的HDMI输入口。

![image](pic/image-20260428151316-vwbp8qg.png)

- 将摄像头与sensor板进行连接，然后将sensor板接在zsks开发板上（注意：本案例使用的sensor是OS04A10，如果你使用其他的sensor，请先修改Makefile里面的SENSOR0_TYPE，然后再重新编译一遍即可）

![image](pic/image-20260428170537-32ijztb.png)

## 7、功能验证

- 在开发板的终端执行下面的命令，运行可执行文件

```
cd /mnt/demo_ohos/hnr_auto

chmod +x ./out/main

./out/main 0
```

- 此时，在HDMI的外接显示屏上即可出现实时码流，如下图所示：

![image](pic/image-20260428151528-smzz9s8.png)

- 如果您看到的现象和下图现象不一致，可以确认一下镜头盖是否未取下来。
- 如果您看到的画面是非常模糊的，您可以尝试左右拧动镜头，进行手动对焦，直到画面清晰。
- 当我们把摄像头置于暗光环境下，当ISO值达到一定阈值后，就会调用AIISP的HNR模型，使得在暗光条件下也能看清画面。
- HNR关闭状态

  ![image-20250919194128847](pic/image-20250919194128847-20260428153445-1h8dz4s.png)
- HNR打开状态

![image-20250919194305216](pic/image-20250919194305216-20260428153445-4c4kto8.png)

- 敲两下回传，即可关闭程序

![image-20250919151519310](pic/image-20250919151519310-20260428153445-ejxtxqc.png)
