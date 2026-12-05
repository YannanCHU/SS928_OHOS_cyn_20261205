## 3.6、opencv_ive算子案例指导

### 3.6.1、opencv_ive 算子案例介绍

* 本案例主要是中山旷视基于opencv开发的IVE算子加速API接口，方便开发者在调用opencv原生算子API的同时实现了IVE硬件加速的效果。

### 3.6.2、目录

```shell
~/pegasus/vendor/zsks/demo/opencv_ive$ ls -lah
|── 001_dilate_demo   # 膨胀操作算子
|── 002_erode_demo    # 腐蚀操作算子
|── 003_sobel_demo    # sobel边缘检测算子
|── 004_bin_and_demo  # 按位与操作算子
|── 005_bin_or_demo   # 按位或操作算子
|── 006_bin_xor_demo  # 按位异或操作算子
|── 007_bin_sub_demo  # 按位差操作算子
|── 008_resize_demo   # 图像缩放操作算子
|── 009_ncc_demo      # 归一化互相关操作算子
|── 010_ccl_demo      # 连通分量标记操作算子
|── 011_filter_demo   # 线性滤波操作算子
|── 012_order_stats_filter_demo # 排序统计滤波操作算子
|── 013_threshold_demo     # 8位阈值操作算子
|── 014_dma                # DMA操作算子
|── 015_threshold_s16_demo #带符号16位图像的阈值操作算子
|── 016_threshold_u16_demo #无符号16位图像的阈值操作算子
|── 017_16bit_to_8bit_demo # 位深转换操作算子
|── 018_integ_demo   # 积分图像操作算子
|── 019_hist_demo    # 直方图操作算子
|── 020_map_demo     # 映射变换操作算子
|── 021_mag_and_ang  # 幅度与角度操作算子
|── 022_add_demo     # 加法操作算子
|── clang.cmake      # clang的编译脚本
|── CMakeLists.txt   # CMake编译脚本
|── cust_stat.sh     # 案例板端推理脚本
|── gcc.cmake        # gcc的编译脚本
└──  Makefile        # MakeFile编译脚本
```

### 3.6.3、编译

* **注意：在编译zsks的demo之前，请确保你已经按照[开发指南中的步骤](../../README.md#2开发指南)把补丁打入对应目录下了**。

* 步骤1：先根据自己选择的操作系统，进入到对应的Pegasus所在目录下。

* 在Ubuntu的命令行终端，分步执行下面的命令，编译 opencv_ive 下的所有案例

  ```sh
  cd ~/pegasus/vendor/zsks/demo/opencv_ive
  
  cd ~/pegasus/os/OpenHarmony/prebuilts/clang/ohos/linux-x86_64
  ln -s  /home/hispark/pegasus/os/OpenHarmony/out/hispark_aifly/ipcamera_hispark_aifly_linux/sysroot  sysroot
  
  # 当你开发板系统镜像烧录的是openharmony，按照下面的命令进行编译
  make clang
  
  # 当你开发板系统镜像烧录的是ubuntu/openeuler，按照下面的命令进行编译
  make gcc
  ```

  * 在out/clang（out/gcc）目录下，生成一系列可执行文件，如下图所示：

  ![image-20260522144612990](pic/image-20260522144612990.png)

### 3.6.4、拷贝可执行程序和依赖文件至开发板的mnt目录下

**方式一：使用SD卡进行资料文件的拷贝**

* 首先需要自己准备一张Micro sd卡(16G 左右即可)，还得有一个Micro sd卡的读卡器。

![image-20221114150205685-20260428155154-4qvikeh](pic/image-20221114150205685-20260428155154-4qvikeh.png)

* 步骤1：将编译后生成的gcc/clang文件夹，以及opensoucre/opencv目录下对于的lib文件夹，拷贝到SD卡中。

* 步骤2：可执行文件拷贝成功后，将内存卡插入开发板的SD卡槽中，可通过挂载的方式挂载到板端，可选择SD卡 mount指令进行挂载。

![image-20260428150712-7avg3km](pic/image-20260428150712-7avg3km.png)

* 在开发板的终端，执行下面的命令进行SD卡的挂载
  * 如果挂载失败，可以参考[这个issue尝试解决](https://gitee.com/HiSpark/HiSpark_NICU2022/issues/I54932?from=project-issue)


```shell
mount -t vfat /dev/mmcblk1p1 /mnt
```

**方式二：使用NFS挂载的方式进行资料文件的拷贝**

* 首先需要自己准备一根网线
* 步骤1：参考[博客链接](https://blog.csdn.net/Wu_GuiMing/article/details/115872995?spm=1001.2014.3001.5501)中的内容，进行nfs的环境搭建
* 步骤2：将编译后生成的gcc/clang文件夹，以及opensoucre/opencv目录下对于的lib文件夹，拷贝到SD卡中。，拷贝到Windows的nfs共享路径下

* 步骤3：在开发板的终端执行下面的命令，将Windows的nfs共享路径挂载至开发板的mnt目录下
  * 注意：这里IP地址请根据你开发板和电脑主机的实际IP地址进行填写


```sh
ifconfig eth0 hw ether 00:d1:f3:09:bd:0c
ifconfig eth0 192.168.137.0 netmask 255.255.255.0
route add default gw 192.168.137.1

mount -o nolock,addr=192.168.137.1 -t nfs 192.168.137.1:/d/nfs /mnt
```

### 3.6.5、功能验证

* 在开发板的终端执行下面的命令，运行可执行文件的运行脚本

```sh
cp /mnt/lib   /usr/  -rf

# 如果是Ubuntu/openeuler系统
cd /mnt/gcc

# 如果是openharmony系统
cd /mnt/clang

chmod +x cust_stat.sh

./cust_stat.sh
```

![image-20260522145457469](pic/image-20260522145457469.png)

