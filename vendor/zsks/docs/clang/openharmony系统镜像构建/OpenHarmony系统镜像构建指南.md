# OpenHarmony系统镜像构建指南

## 1、导入docker至服务器(或安装虚拟机)并搭建开发环境

* 注意：由于我们使用的是服务器，所以使用Ubuntu20.04的docker作为本文的编译容器。如果你本地有虚拟机，可直接使用虚拟机或者WSL都可以，但由于openharmony的编译环境的一些限制，目前主要支持Ubuntu18.04和Ubuntu20.04
* **如果你使用的是docker容器，那就从步骤1开始，如果你使用的是虚拟机，那就从步骤2开始。**

![image-20260421102341807](pic/image-20260421102341807.png)

### 步骤1：下载并导入docker容器

* 访问下面的链接，下载Ubuntu 20.04的docker镜像，并把ubuntu20.04_docker_image.tar压缩包上传到你的服务器中。

```sh
https://pan.baidu.com/s/1vVdYX3G22iAFg6LxRZx38g?pwd=w68u
```

* 在服务器的命令行执行下面的命令，将docker镜像导入服务器中

```sh
docker load < ubuntu20.04_docker_image.tar
```

![image-20260421102827514](pic/image-20260421102827514.png)

* 在服务器的命令行执行下面的命令，查看镜像的ID号

```sh
docker images ubuntu
```

![image-20260421103111218](pic/image-20260421103111218.png)

* 在服务器的命令行执行下面的命令，创建自己的容器，用于搭建Pegasus开发环境
  * 注意：openharmony是你创建的容器名字（根据实际情况进行修改）
  * /home/wgm/docker_share：是宿主机的共享路径（根据实际情况进行修改）
  * /home/share：是容器的共享路径
  * 9df6d6105df2：是Ubuntu 20.04的镜像ID号

```sh
docker run -itd --net=host --name openharmony -v /home/wgm/docker_share:/home/share 9df6d6105df2  /bin/bash
```

![image-20260421103650983](pic/image-20260421103650983.png)

* 在服务器的命令行执行下面的命令，进入docker容器中

```sh
docker exec -it openharmony bash
```

![image-20260421103839932](pic/image-20260421103839932.png)

### 步骤2：安装依赖软件

* 在docker的命令行执行下面的命令，安装依赖软件包

```sh
cd

# 1. 备份并写入华为云 HTTP 源
cp /etc/apt/sources.list /etc/apt/sources.list.bak

cat > /etc/apt/sources.list << 'EOF'
deb http://mirrors.huaweicloud.com/ubuntu/ focal main restricted universe multiverse
deb http://mirrors.huaweicloud.com/ubuntu/ focal-security main restricted universe multiverse
deb http://mirrors.huaweicloud.com/ubuntu/ focal-updates main restricted universe multiverse
deb http://mirrors.huaweicloud.com/ubuntu/ focal-proposed main restricted universe multiverse
deb http://mirrors.huaweicloud.com/ubuntu/ focal-backports main restricted universe multiverse
EOF

# 2. 更新并安装证书包
apt-get clean
apt-get update
apt-get install -y ca-certificates

apt-get update -y  && apt-get upgrade -y  
```

![image-20260421105024696](pic/image-20260421105024696.png)

```sh
apt install git git-lfs curl -y vim curl wget net-tools

apt-get install -y apt-utils binutils bison flex bc build-essential make mtd-utils gcc-arm-linux-gnueabi u-boot-tools python3.9 python3-pip git zip unzip curl wget gcc g++ ruby dosfstools mtools default-jre default-jdk scons python3-distutils perl openssl libssl-dev cpio git-lfs m4 ccache zlib1g-dev tar rsync liblz4-tool genext2fs binutils-dev device-tree-compiler e2fsprogs git-core gnupg gnutls-bin gperf lib32ncurses5-dev libffi-dev zlib* libelf-dev libx11-dev libgl1-mesa-dev lib32z1-dev xsltproc x11proto-core-dev libc6-dev-i386 libxml2-dev lib32z-dev libdwarf-dev 

apt-get install -y grsync xxd libglib2.0-dev libpixman-1-dev kmod jfsutils reiserfsprogs xfsprogs squashfs-tools  pcmciautils quota ppp libtinfo-dev libtinfo5 libncurses5 libncurses5-dev libncursesw5 libstdc++6  gcc-arm-none-eabi vim ssh locales doxygen
apt-get install -y libxinerama-dev libxcursor-dev libxrandr-dev libxi-dev

# 确保repo内有内容，如果没有，可以通过浏览器方式下载
curl -s https://gitee.com/oschina/repo/raw/fork_flow/repo-py3 > repo

cp repo /usr/local/bin/repo

chmod a+x /usr/local/bin/repo

pip3 install -i https://repo.huaweicloud.com/repository/pypi/simple requests

pip3 install --trusted-host https://repo.huaweicloud.com -i https://repo.huaweicloud.com/repository/pypi/simple requests setuptools pymongo kconfiglib pycryptodome ecdsa ohos-build pyyaml prompt_toolkit==1.0.14 redis json2html yagmail python-jenkins 

pip3 install esdk-obs-python --trusted-host pypi.org 

pip3 install six --upgrade --ignore-installed six

# 根据自己python的版本进行修改
ln -s /usr/bin/python3.9  /usr/bin/python
 
apt-get update && apt-get install -y wget xz-utils libstdc++6

mkdir -p /opt/nodejs && cd /opt/nodejs
wget https://nodejs.org/download/release/v14.21.1/node-v14.21.1-linux-x64.tar.xz

tar -xf node-v14.21.1-linux-x64.tar.xz

echo 'export PATH=/opt/nodejs/node-v14.21.1-linux-x64/bin:$PATH' >> ~/.bashrc

source ~/.bashrc

rm /bin/sh && ln -s /bin/bash /bin/sh
```

## 2、Pegasus代码下载及OHOS整编

### 步骤1：下载Pegasus代码构建编译环境

* 在docker的命令行执行下面的命令，下载Pegasus代码

```sh
cd ~

git clone https://gitee.com/zsks_3403/pegasus.git
cd pegasus
git submodule init
git submodule update platform/ss928v100_clang platform/ss928v100_gcc

# 配置您的gitee账号和邮箱

git config --global url."https://gitee.com/".insteadOf "git@gitee.com:"
git config --global url."https://".insteadOf "git://"

git config --global user.name "你的gitee账号" 

git config --global user.email "你的gitee邮箱" 

git config --global credential.helper store

# 创建/修改 SSH 配置，自动接受新主机密钥
mkdir -p ~/.ssh

cat >> ~/.ssh/config << 'EOF'
Host gitee.com
    StrictHostKeyChecking no
    UserKnownHostsFile /dev/null
EOF

chmod 600 ~/.ssh/config

cd os/OpenHarmony
repo init -u https://gitee.com/HiSpark/pegasus.git -m os/OpenHarmony/manifest/devboard_hispark_aifly_5.1.0.xml
repo sync -c
repo forall -c 'git lfs pull'
```

![image-20260421115001620](pic/image-20260421115001620.png)

* 在容器的命令行终端执行下面的命令，下载依赖软件，整编openharmony源码

```sh
./manifest/prebuilts_setup.sh

prebuilts/python/linux-x86/3.11.4/bin/python3 -m pip install pyyaml -i https://repo.huaweicloud.com/repository/pypi/simple --trusted-host repo.huaweicloud.com

source ~/.bashrc

command -v clang
```

![image-20260421123038017](pic/image-20260421123038017.png)

![image-20260421123459345](pic/image-20260421123459345.png)

![image-20260421123540935](pic/image-20260421123540935.png)

* 如果执行上面的命令，mbedtls和trusted_firmware一直下载不下来，可以修改./manifest/prebuilts_setup.sh文件，然后把下载这两个文件的两行注释掉。然后再执行下面的命令，通过百度网盘下载，并拷贝到对应目录下。

![image-20260422115738545](pic/image-20260422115738545.png)

![image-20260422115642246](pic/image-20260422115642246.png)

* 访问百度网盘链接，下载第三方软件至你的服务器的共享目录： https://pan.baidu.com/s/1N6NVyztOJdBMSoblnlGDXg 提取码: 2awe 
* 在容器的命令行终端执行下面的命令，把第三方软件复制到对应目录下

```sh
cp  /home/share/mbedtls-2.16.10.tar.gz   /root/pegasus/os/OpenHarmony/device/soc/hisilicon/hi3403v100/sdk_linux/open_source/mbedtls

cp  /home/share/arm-trusted-firmware-2.2.tar.gz    /root/pegasus/os/OpenHarmony/device/soc/hisilicon/hi3403v100/sdk_linux/open_source/trusted-firmware-a
```

![image-20260421122601059](pic/image-20260421122601059.png)

### 步骤2：初次编译OHOS全量代码

1. 进入hispark_aifly OpenHarmony代码根目录`os/OpenHarmony`。

2. 初次编译需要打补丁，添加编译参数`--patch`，执行如下编译命令，成功之后显示`=====build successful=====`。

   ```
   ./build.sh --product-name=ipcamera_hispark_aifly_linux --ccache --no-prebuilt-sdk --patch --gn-args build_xts=true
   ```

   > **说明：** 若要编译hispark_aiflylite，执行如下编译命令
   >
   > ```
   > ./build.sh --product-name=ipcamera_hispark_aiflylite_linux --ccache --no-prebuilt-sdk --patch --gn-args build_xts=true
   > ```

3. 编译参数说明：

   | 参数                       | 说明                                                         |
   | -------------------------- | ------------------------------------------------------------ |
   | `--product-name`           | 指定产品名称，如`ipcamera_hispark_aifly_linux`或`ipcamera_hispark_aiflylite_linux` |
   | `--ccache`                 | 启用编译缓存，加速后续编译                                   |
   | `--no-prebuilt-sdk`        | 跳过SDK子系统的编译                                          |
   | `--patch`                  | 初次编译时自动应用patches目录下的补丁文件                    |
   | `--gn-args build_xts=true` | 启用XTS兼容性测试组件编译，用于通过OpenHarmony兼容性认证     |

   > **说明：**
   >
   > - patch配置见：`os/OpenHarmony/vendor/hisilicon/hispark_aifly_linux/patch.yml` 文件。
   > - 全量编译之前会先执行打patch操作，若patch应用失败，编译流程将中断。
   > - 当patch失败时，需先执行`rm -rf out`清理输出目录，再重新触发编译命令。
   > - 如需撤销patch.yml中所有patch，执行`os/OpenHarmony/vendor/hisilicon/hispark_aifly_linux`下的`patch_revert.py`脚本：
   >
   > ```
   > cd os/OpenHarmony/vendor/hisilicon/hispark_aifly_linux
   > python3 patch_revert.py
   > ```
   >
   > - 也可手动撤销单个patch，例如撤销build仓patch，可在build目录下执行：
   >
   > ```
   > patch -p1 -R < ../../device/soc/hisilicon/patches/build/build_001.patch
   > ```

![image-20260421123702378](pic/image-20260421123702378.png)

* 如下图所示，就说明openharmony编译完成。

![image-20260421124418852](pic/image-20260421124418852.png)

* 后续需要再次编译（打完patch后），跳过打patch环节，去掉编译参数`--patch`，执行命令：

```
rm -rf ./out

./build.sh --product-name=ipcamera_hispark_aifly_linux --ccache --no-prebuilt-sdk --gn-args build_xts=true
```

> **说明：** OpenHarmony版本需全量重编时，可以先`rm -rf ./out`，再重新执行编译命令。

![image-20260421130830256](pic/image-20260421130830256.png)

* hispark_aifly和hispark_aiflylite OpenHarmony版本，编译好的镜像文件在如下目录。

```
os/OpenHarmony/out/hispark_aifly/ipcamera_hispark_aifly_linux
```

需要烧录的镜像文件包括：

| 文件                  | 说明                        |
| --------------------- | --------------------------- |
| `boot_image.bin`      | bootloader镜像              |
| `uboot_env.bin`       | uboot环境变量               |
| `fip.bin`             | 内核镜像（含ATF安全加固头） |
| `rootfs_ext4.img`     | 根文件系统镜像              |
| `userfs_ext4.img`     | 用户文件系统镜像            |
| `userdata_ext4.img`   | 用户数据镜像                |
| `emmc_burn_table.xml` | 烧写配置文件                |

## 3、关闭媒体和图形进程

**注意：如果您需要使用OpenHarmony的桌面，请忽略此步骤。**

>  **注意：** 在鸿蒙系统下运行SDK sample前需要关闭媒体和图形进程，具体操作方法为：
>
> 1. 修改产品配置文件 `os/OpenHarmony/vendor/hisilicon/hispark_aifly_linux/config.json`，删除 `window`、`graphic`、`multimedia` 和 `applications` 子系统配置。
>
> ![image-20260421150042259](pic/image-20260421150042259.png)
>
> 2. 修改初始化脚本 `os/OpenHarmony/vendor/hisilicon/hispark_aifly_linux/init_configs/init_linux_openharmony.cfg`，删除 `"start media_server",`  `"start wms_server",` `"start apphilogcat",`。
>
> ![image-20260421150342685](pic/image-20260421150342685.png)
>
> ![image-20260421150225201](pic/image-20260421150225201.png)

3. 修改初始化脚本 `pegasus/os/OpenHarmony/vendor/hisilicon/hispark_aifly_linux/init_configs/etc/init.d/S82ohos`，把`-display drm`改为`-display fb`。

![image-20260422102307076](pic/image-20260422102307076.png)

## 3、配置交叉编译环境并测试编译SDK sample案例

* SDK包中提供内核驱动源码和Sample源码，可以通过源码进行编译。编译SDK sample前，需要先配置SYSROOT_PATH环境变量。

1. 配置之前请先执行OpenHarmony编译，编译生成依赖的sysroot。

   >  **说明：** 使用LLVM-Clang工具链来编译SDK sample时，会依赖OpenHarmony编译后的产物：os/OpenHarmony/out/hispark_aifly/ipcamera_hispark_aifly_linux/sysroot，因此需要提前进行OpenHarmony编译。

2. 假设工具链的sysroot路径为`~/pegasus/os/OpenHarmony/out/hispark_aifly/ipcamera_hispark_aifly_linux/sysroot`，将工具链的sysroot设置到环境变量SYSROOT_PATH。

   ```
   export SYSROOT_PATH=~/pegasus/os/OpenHarmony/out/hispark_aifly/ipcamera_hispark_aifly_linux/sysroot
   ```

3. 检查SYSROOT_PATH配置是否生效。

   ```
   echo $SYSROOT_PATH
   ```

4. 进入`os/OpenHarmony/device/soc/hisilicon/hi3403v100/sdk_linux/smp/a55_linux/mpp/sample`，执行：

   ```
   cd device/soc/hisilicon/hi3403v100/sdk_linux/smp/a55_linux/mpp/sample
   
   make clean && make
   ```

   编译完成后，各sample可执行文件位于`os/OpenHarmony/device/soc/hisilicon/hi3403v100/sdk_linux/smp/a55_linux/mpp/sample`对应的目录下。

![image-20260421131406859](pic/image-20260421131406859.png)

## 5、搭建中山旷视案例编译环境

### 步骤1：打入补丁

* **注意：如果您需要使用OpenHarmony的桌面，请注释掉patch_build.sh中的截图红框内容，再进行下面的步骤 。**

![image-20260429115025720](pic/image-20260429115025720.png)

* 在服务器的命令行，执行下面的命令，将vendor/zsks/patch/中的补丁打入Pegasus所对应的目录下。

```sh
cd ~/pegasus/vendor/zsks

./patch_build.sh -clang
```

![image-20251231153153868](pic/image-20251231153153868.png)

### 步骤2：整编OHOS代码

* 在服务器的命令行，执行下面的命令，整编OHOS代码

```sh
cd  ~/pegasus/os/OpenHarmony/

rm out -rf

./build.sh --product-name=ipcamera_hispark_aifly_linux --ccache --no-prebuilt-sdk --gn-args build_xts=true
```

![image-20260421150722405](pic/image-20260421150722405.png)

* hispark_aifly和hispark_aiflylite OpenHarmony版本，编译好的镜像文件在如下目录。

```
~/Pegasus/os/OpenHarmony/out/hispark_aifly/ipcamera_hispark_aifly_linux
```

* 镜像文件如下：

![image-20260421151326256](pic/image-20260421151326256.png)

| 文件                  | 说明                        |
| --------------------- | --------------------------- |
| `boot_image.bin`      | bootloader镜像              |
| `uboot_env.bin`       | uboot环境变量               |
| `fip.bin`             | 内核镜像（含ATF安全加固头） |
| `rootfs_ext4.img`     | 根文件系统镜像              |
| `userfs_ext4.img`     | 用户文件系统镜像            |
| `userdata_ext4.img`   | 用户数据镜像                |
| `emmc_burn_table.xml` | 烧写配置文件                |

1. OpenHarmony编译出的`os/OpenHarmony/out/hispark_aifly/ipcamera_hispark_aifly_linux`目录下默认是EMMC。
2. 参考[uboot编译](https://gitee.com/HiSpark/pegasus/blob/master/docs/zh-CN/OpenHarmony Small版本使用指南/OpenHarmony Small版本使用指南.md#uboot编译)生成boot_image.bin。

### 步骤3：烧录固件

* 使用[ToolPlatform工具](https://gitee.com/link?target=https%3A%2F%2Fhispark-obs.obs.cn-east-3.myhuaweicloud.com%2FToolPlatform-1.0.11-win32-x86_64.zip)烧录镜像，请自行下载并解压ToolPlatform工具压缩包，并双击打开ToolPlatform.exe

  * 使用网线将开发板与你的工作电脑进行直连。并确保在自己电脑能够看到对应的以太网卡。

  ![image-20260105101437696](pic/image-20260105101437696.png)

  * 使用USB转type-c线，将type-c口接入开发板的debug口，USB口接入电脑的USB口，确保电脑的设备管理器能够识别到对应的串口号。

  ![image-20260105101457680](pic/image-20260105101457680.png)

  * 具体接线方式如下所示：

![image-20260421151736921](pic/image-20260421151736921.png)

* 将服务器中的boot_image_4GB.bin、uboot_env_4GB.bin、fip.bin、rootfs_ext4.img、userfs_ext4.img、userdata_ext4.img 、emmc_burn_table.xml镜像文件下载到本地电脑。然后点击烧写eMMC，点击浏览按钮把xml打开，此时就会把所有镜像文件导入到toolplatform。点击左上角的刷新按钮，把串口配置为开发板所对应的串口号，服务器IP选择为开发板在电脑生成的网卡IP地址（如果没有自己手动配置一个）。

![image-20260105101750596](pic/image-20260105101750596.png)

* 第一次烧写完成后，需要配置bootargs，脚本如下

```sh
env default -a;
setenv bootargs 'mem=512M console=ttyAMA0,115200 clk_ignore_unused rw rootwait root=/dev/mmcblk0p4 rootfstype=ext4 blkdevparts=mmcblk0:512K(fastboot),512K(env),20M(kernel),2048M(rootfs),50M(userfs),-(userdata)';
setenv bootcmd 'mmc read 0 0x50000000 0x800 0xA000; bootm 50000000';
setenv bootdelay 1;
saveenv;
re
```



