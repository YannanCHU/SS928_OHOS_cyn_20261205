# Ubuntu系统镜像构建指南

## 1、搭建开发环境

* 注意：本文档使用的是Ubuntu22.04的虚拟机，请参考本文档之前先您先安装好自己的Ubuntu22.04

### 1.1、安装依赖软件

* 在命令行执行下面的命令，安装依赖软件包

```sh
# 2. 更新并安装证书包
sudo apt-get clean && sudo  apt-get update  && sudo  apt-get upgrade -y  

# 安装deb软件包， 如果是ubuntu20.04系统请直接安装python3.9，如果是ubuntu18.04请改为安装python3.8，这里是ubuntu22.04下面直接安装python3即可。
sudo  apt install git git-lfs curl vim curl wget net-tools  -y

sudo  apt-get install -y apt-utils binutils bison flex bc build-essential make mtd-utils gcc-arm-linux-gnueabi u-boot-tools python3 python3-pip git zip unzip curl wget gcc g++ ruby dosfstools mtools default-jre default-jdk scons python3-distutils perl openssl libssl-dev cpio git-lfs m4 ccache zlib1g-dev tar rsync liblz4-tool genext2fs binutils-dev device-tree-compiler e2fsprogs git-core gnupg gnutls-bin gperf lib32ncurses5-dev libffi-dev zlib* libelf-dev libx11-dev libgl1-mesa-dev lib32z1-dev xsltproc x11proto-core-dev libc6-dev-i386 libxml2-dev lib32z-dev libdwarf-dev

sudo  apt-get install -y grsync xxd libglib2.0-dev libpixman-1-dev kmod jfsutils reiserfsprogs xfsprogs squashfs-tools  pcmciautils quota ppp libtinfo-dev libtinfo5 libncurses5 libncurses5-dev libncursesw5 libstdc++6  gcc-arm-none-eabi vim ssh locales doxygen

sudo  apt-get install -y libxinerama-dev libxcursor-dev libxrandr-dev libxi-dev

# 下载repo文件，确保repo中是否有内容，如果没有的话，可以把下面的链接在浏览器打开，然后保存到repo中
curl -s https://gitee.com/oschina/repo/raw/fork_flow/repo-py3 >repo
sudo  cp repo /usr/bin/repo
sudo  chmod +x /usr/bin/repo

# 安装python依赖
pip3 install --trusted-host https://repo.huaweicloud.com -i https://repo.huaweicloud.com/repository/pypi/simple requests setuptools pymongo kconfiglib pycryptodome ecdsa ohos-build pyyaml prompt_toolkit==1.0.14 redis json2html yagmail python-jenkins

pip3 install esdk-obs-python --trusted-host pypi.org -i https://repo.huaweicloud.com/repository/pypi/simple

pip3 install six --upgrade --ignore-installed six -i https://repo.huaweicloud.com/repository/pypi/simple

# 创建python软连接
sudo  ln -s /usr/bin/python3 /usr/bin/python

# 切换shell类型
sudo rm /bin/sh && sudo ln -s /bin/bash /bin/sh
```

## 2、Pegasus代码下载及整编SDK

### 步骤1：下载Pegasus代码

* 在docker的命令行执行下面的命令，下载Pegasus代码

```sh
cd ~

git clone https://gitee.com/zsks_3403/pegasus.git
cd pegasus
git submodule init
git submodule update  platform/ss928v100_gcc
```

* 访问百度网盘链接，下载第三方软件至你的服务器的家目录目录： https://pan.baidu.com/s/1N6NVyztOJdBMSoblnlGDXg 提取码: 2awe 
* 在容器的命令行终端执行下面的命令，把第三方软件复制到对应目录下

```sh
cd ~

cp  ~/mbedtls-2.16.10.tar.gz              ~/pegasus/platform/ss928v100_gcc/open_source/mbedtls
cp  ~/linux-6.6.86.tar.gz                 ~/pegasus/platform/ss928v100_gcc/open_source/linux
cp  ~/arm-trusted-firmware-2.2.tar.gz     ~/pegasus/platform/ss928v100_gcc/open_source/trusted-firmware-a
cp  ~/u-boot-2020.01.tar.bz2              ~/pegasus/platform/ss928v100_gcc/open_source/u-boot
```

### 步骤2：安装交叉编译链

- 点击[这里](https://gitee.com/openeuler/yocto-meta-openeuler/releases)，按照下图下载0.1.8的arm64版本的所有压缩包。

![image-20251028104357994](pic/image-20251028104357994.png)

- 将arm64版本的所有压缩包拷贝至Ubuntu 用户主目录下，执行下面命令合成交叉工具链压缩包并解压。

```
cd ~

cat 1_openeuler_gcc_arm64le.tar.gz 2_openeuler_gcc_arm64le.tar.gz 3_openeuler_gcc_arm64le.tar.gz 4_openeuler_gcc_arm64le.tar.gz > openeuler_gcc_arm64le.tar.gz

rm 1_openeuler_gcc_arm64le.tar.gz 2_openeuler_gcc_arm64le.tar.gz 3_openeuler_gcc_arm64le.tar.gz 4_openeuler_gcc_arm64le.tar.gz

tar -xzvf openeuler_gcc_arm64le.tar.gz
rm -rf openeuler_gcc_arm64le.tar.gz
```

- 此时交叉编译工具链的可执行文件在`openeuler_gcc_arm64le/bin/`下。

![image-20260513211102880](pic/image-20260513211102880.png)

- 执行下面命令打开`~/.bashrc`文件，将`export PATH="/home/hispark/openeuler_gcc_arm64le/bin:$PATH"`添加到文件末尾，这里请根据自己的时间情况进行修改。

```
vim ~/.bashrc
```

![image-20260513211150292](pic/image-20260513211150292.png)

- 执行下面命令生效环境。

```
source ~/.bashrc
```

- 检查交叉编译工具链是否生效。

```
aarch64-openeuler-linux-gnu-gcc -v
```

![image-20260513211225030](pic/image-20260513211225030.png)

### 步骤3：打入zsks的patch

* 在服务器的命令行执行下面的命令，把zsks的补丁打入到ss928v100_gcc中

```sh
cd ~/pegasus/vendor/zsks/

./patch_build.sh  -gcc
```

![image-20260513211343551](pic/image-20260513211343551.png)

### 步骤4：整编SDK

* 在服务器的命令行执行下面的命令，整编 ss928v100_gcc

```sh
cd ~/pegasus/platform/ss928v100_gcc/osdrv

make LLVM=0 BOOT_MEDIA=emmc CHIP=ss928v100 all
```

- 编译生成的镜像位于 osdrv/pub/xxx 目录，包括：

  - boot_image.bin 为 bootloader 镜像。
  - u-boot-ss928v100.bin 为 u-boot 镜像（OTP 使能快速启动时使用）。
  - uImage_ss928v100 为 Linux 内核镜像。

  ![image-20260507172444711](pic/image-20260507172444711.png)

* 当然你也可以进行单独编译

  * 单编 uboot

    - 进入`~/pegasus/platform/ss928v100_gcc/osdrv`，执行编译命令，编译生成的镜像位于 osdrv/pub/xxx 目录下。

    ```
    make BOOT_MEDIA=emmc gslboot_build -j 20
    ```

  * 单编kernel

    * 进入`~/pegasus/platform/ss928v100_gcc/osdrv`，执行编译命令，编译生成的镜像位于 osdrv/pub/xxx 目录下。

    ```
    make LLVM=0 BOOT_MEDIA=emmc atf -j 20
    ```

### 步骤5：编译ko

- 进入`~/pegasus/platform/ss928v100_gcc/smp/a55_linux/mpp/out/obj`，执行编译命令，生成的ko文件在`~/pegasus/platform/ss928v100_gcc/smp/a55_linux/mpp/out/ko`目录下。

```sh
cd ~/pegasus/platform/ss928v100_gcc/smp/a55_linux/mpp/out/obj

make
```

![image-20260507172725771](pic/image-20260507172725771.png)

### 步骤6：编译SDK的sample案例

- 进入`~/pegasus/platform/ss928v100_gcc/smp/a55_linux/mpp/sample`，执行编译命令，生成的可执行文件在各个sample目录下。

```sh
cd ~/pegasus/platform/ss928v100_gcc/smp/a55_linux/mpp/sample

make
```

##  3、制作Ubuntu文件系统

* **如果你需要桌面版本的，请参考3.1章节，如果不需要桌面版本的，请参考3.2章节**

### 3.1、制作带桌面的Ubuntu文件系统

#### 步骤1：下载并解压Ubuntu文件系统

* 在服务器的命令行执行下面的命令，下载Ubuntu22.04.5的文件系统压缩包并进行解压

```sh
cd  ~/pegasus/os/Ubuntu/

wget https://cdimage.ubuntu.com/ubuntu-base/releases/24.04/release/ubuntu-base-24.04.4-base-arm64.tar.gz

mkdir rootfs_desktop

tar -zxvf ubuntu-base-24.04.4-base-arm64.tar.gz  -C rootfs_desktop/
```

#### 步骤2：安装arm64模拟组件

* 在服务器的命令行终端，执行下面的命令，安装arm64模拟组件

```sh
sudo apt-get install qemu-user-static binfmt-support  -y

sudo update-binfmts --enable qemu-aarch64

sudo cp -a /usr/bin/qemu-aarch64-static rootfs_desktop/usr/bin/

sudo cp -b /etc/resolv.conf rootfs_desktop/etc/resolv.conf
```

#### 步骤3：进入Ubuntu虚拟环境安装基础系统软件

* 在服务器的命令行终端，执行下面的命令，挂载文件系统，

```sh
# 将编译服务器与Ubuntu虚拟环境的相关目录进行挂载

sudo mount -t proc /proc rootfs_desktop/proc

sudo  mount -t sysfs /sys rootfs_desktop/sys

sudo  mount -o bind /dev rootfs_desktop/dev

sudo  mount -o bind /dev/pts rootfs_desktop/dev/pts   
```

* 以root角色进入Ubuntu虚拟环境（后续部署到板端的），并安装基础的系统软件

```sh
# 以root角色进入Ubuntu虚拟环境
sudo chroot rootfs_desktop/   /bin/bash

chmod 777 tmp

echo 'ubuntu.zsks' > /etc/hostname

echo "127.0.0.1 localhost " > /etc/hosts

apt update && apt upgrade -y && apt install vim  -y

cp /etc/apt/sources.list /etc/apt/sources.list_back

vim /etc/apt/sources.list
```

![image-20260513212512170](pic/image-20260513212512170.png)

* 配置下载源,将/etc/apt/sources.list中的内容修改为下方的下载源

```sh
deb https://mirrors.aliyun.com/ubuntu-ports/ noble main restricted universe multiverse
deb-src https://mirrors.aliyun.com/ubuntu-ports/ noble main restricted universe multiverse

deb https://mirrors.aliyun.com/ubuntu-ports/ noble-security main restricted universe multiverse
deb-src https://mirrors.aliyun.com/ubuntu-ports/ noble-security main restricted universe multiverse

deb https://mirrors.aliyun.com/ubuntu-ports/ noble-updates main restricted universe multiverse
deb-src https://mirrors.aliyun.com/ubuntu-ports/ noble-updates main restricted universe multiverse

deb https://mirrors.aliyun.com/ubuntu-ports/ noble-backports main restricted universe multiverse
deb-src https://mirrors.aliyun.com/ubuntu-ports/ noble-backports main restricted universe multiverse
```

* 更新并下载依赖软件

```sh
sed -i 's|https://mirrors.aliyun.com|http://mirrors.aliyun.com|g' /etc/apt/sources.list

# 更新源（HTTP 模式应能成功）
apt clean && apt update
# 安装证书包
apt install -y ca-certificates

update-ca-certificates --fresh

sed -i 's|http://mirrors.aliyun.com|https://mirrors.aliyun.com|g' /etc/apt/sources.list
apt update &&  apt upgrade -y && apt-get install -y init udev fbset sudo nano kmod net-tools ethtool ifupdown rsyslog htop iputils-ping ssh resolvconf v4l-utils  wpasupplicant nfs-common busybox openbsd-inetd telnetd   network-manager nfs-kernel-server && apt-get install -y xfce4 lightdm lightdm-gtk-greeter xfce4-goodies thunar xfce4-terminal alsa-utils python3-opencv ffmpeg

ln -s lib lib64
```

![image-20260508180755330](pic/image-20260508180755330.png)

* 新增用户，并配置相关文件的权限

```sh
apt-get install -y openssh-server sudo

useradd -ms /bin/bash -G adm,sudo zsks

echo "zsks:zsks" | chpasswd

cp -n /root/.bashrc /root/.profile /home/zsks/

chown zsks:zsks /home/zsks/.bashrc /home/zsks/.profile

chmod 644 /home/zsks/.bashrc /home/zsks/.profile

chown root:root /usr/bin/sudo

chmod 4755 /usr/bin/sudo

chown -R root:root /etc/sudoers.d

chown root:root /etc/sudoers

passwd root
#输出密码：root
passwd  zsks
#输入密码：zsks
apt-get clean
```

* 创建一个/usr/lib/systemd/system/autorun.service服务，并把下面的内容复制进去

```sh
#start
[Unit]
Description=Setup hisilicon platform environment
#Before=lightdm.service
After=NetworkManager.service

[Service]
Type=forking
ExecStart=/usr/bin/zsks_autorun.sh

[Install]
WantedBy=multi-user.target
#end
```

![image-20260507203625817](pic/image-20260507203625817.png)

* 创建一个/usr/bin/zsks_autorun.sh脚本，并把下面的内容复制进去

```sh
#!/bin/bash

if [ ! -f /.rootfs_resized ]; then
    echo "[INFO] 首次启动：尝试扩展根文件系统..."
    
    if [ -b /dev/mmcblk0p3 ]; then
        # 执行扩容（在线）
        if resize2fs /dev/mmcblk0p3 >/tmp/resize2fs.log 2>&1; then
            echo "[INFO] 根文件系统扩展成功"
            touch /.rootfs_resized && sync
        else
            echo "[WARN] resize2fs 失败，见 /tmp/resize2fs.log"
        fi
    else
        echo "[WARN] /dev/mmcblk0p3 不存在，跳过扩容"
    fi
fi

cd /ko
bash load_ss928v100_ubuntu -i
ldconfig
sleep 2
systemctl stop lightdm
ss928_fb_tool&
sleep 3
systemctl start lightdm
```

* 添加libcamera配置

~~~bash
# 创建 libcamera 环境变量配置文件
echo 'export LIBCAMERA_IPA_MODULE_PATH=/usr/lib/libcamera/ipa' > /etc/profile.d/libcamera.sh
chmod +x /etc/profile.d/libcamera.sh

# 将 zsks 用户加入 video 用户组
usermod -aG video zsks

# 创建 udev 规则，开放摄像头设备权限
cat <<EOF > /etc/udev/rules.d/99-camera-perm.rules
SUBSYSTEM=="media", GROUP="video", MODE="0660"
SUBSYSTEM=="video4linux", GROUP="video", MODE="0660"
EOFs

# 4. 确保 udev 服务开机自启
systemctl enable systemd-udevd
~~~

![image-20260519151035611](./pic/image-20260519151035611.png)

![image-20260519151054326](./pic/image-20260519151054326.png)

* 启动服务

```sh
chmod 777 /usr/bin/zsks_autorun.sh

systemctl enable autorun.service
```

#### 步骤4：退出Ubuntu虚拟环境

* 在编译服务器的命令行终端，执行下面的命令，退出Ubuntu虚拟环境，并卸载刚挂载的文件目录。

```sh
exit

sudo umount rootfs_desktop/proc

sudo umount rootfs_desktop/sys

sudo umount rootfs_desktop/dev/pts

sudo umount rootfs_desktop/dev
```

#### 步骤5：依赖至文件系统

* 在服务器的命令行执行下面的命令，拷贝ko、so、可执行文件至文件系统
* 注意：可参考[链接](https://gitee.com/HiSpark/pegasus/blob/master/vendor/zsks/docs/gcc/libcamera/README.md)获取制作libcamera_install的方法。

```sh
cp ~/pegasus/platform/ss928v100_gcc/smp/a55_linux/mpp/out/lib/*  rootfs_desktop/usr/lib/ -rf

cp ~/pegasus/platform/ss928v100_gcc/smp/a55_linux/mpp/out/ko   rootfs_desktop/ -rf

cp ~/pegasus/vendor/zsks/patch/gcc/ss928_fb_tool  rootfs_desktop/usr/bin/
cp ~/pegasus/vendor/zsks/patch/gcc/load_ss928v100_ubuntu  rootfs_desktop/ko/

# 1. 拷贝 libcamera 的库文件 (.so)
cp ~/libcamera_install/lib/* rootfs_desktop/usr/lib/ -rf

# 2. 拷贝 libcamera 的可执行文件 (bin)
cp ~/libcamera_install/bin/* rootfs_desktop/usr/bin/ -rf

#3.赋予 cam 及相关工具可执行权限
chmod +x rootfs_desktop/usr/bin/cam
chmod +x rootfs_desktop/usr/bin/libcamera-*

chmod 777  rootfs_desktop/usr/bin/ss928_fb_tool
```

#### 步骤6、打包文件系统

* 在服务器的命令行执行下面的命令，将rootfs打包成文件系统
* 注意：本文的路径可能与你的不同，请自行修改调整

```sh
# 备注: 修改为 4GB 镜像 (8388608 = 4G*1024*1024*1024 / 512)
dd if=/dev/zero of=rootfs.img bs=512 count=8388608

# 下面的命令都一致
mkfs.ext4 rootfs.img

mkdir rootfs_ubuntu24.04_desktop

sudo mount rootfs.img rootfs_ubuntu24.04_desktop

sudo  cp -a rootfs_desktop/* rootfs_ubuntu24.04_desktop/

sync

sudo umount rootfs_ubuntu24.04_desktop
```



### 3.2、制作无桌面的Ubuntu文件系统

#### 步骤1：下载并解压Ubuntu文件系统

* 在服务器的命令行执行下面的命令，下载Ubuntu22.04.5的文件系统压缩包并进行解压

```sh
cd  ~/pegasus/os/Ubuntu/

wget https://cdimage.ubuntu.com/ubuntu-base/releases/24.04/release/ubuntu-base-24.04.4-base-arm64.tar.gz

mkdir rootfs_nodesktop

tar -zxvf ubuntu-base-24.04.4-base-arm64.tar.gz  -C rootfs_nodesktop/
```

#### 步骤2：安装arm64模拟组件

* 在服务器的命令行终端，执行下面的命令，安装arm64模拟组件

```sh
sudo apt-get install qemu-user-static binfmt-support  -y

update-binfmts --enable qemu-aarch64

sudo cp -a /usr/bin/qemu-aarch64-static rootfs_nodesktop/usr/bin/

sudo cp -b /etc/resolv.conf rootfs_nodesktop/etc/resolv.conf
```

#### 步骤3：进入Ubuntu虚拟环境安装基础系统软件

* 在服务器的命令行终端，执行下面的命令，挂载文件系统，

```sh
# 将编译服务器与Ubuntu虚拟环境的相关目录进行挂载

sudo mount -t proc /proc rootfs_nodesktop/proc

sudo  mount -t sysfs /sys rootfs_nodesktop/sys

sudo  mount -o bind /dev rootfs_nodesktop/dev

sudo  mount -o bind /dev/pts rootfs_nodesktop/dev/pts   	
```

* 以root角色进入Ubuntu虚拟环境（后续部署到板端的），并安装基础的系统软件

```sh
# 以root角色进入Ubuntu虚拟环境
sudo chroot rootfs_nodesktop/   /bin/bash

chmod 777 tmp

echo 'ubuntu.zsks' > /etc/hostname

echo "127.0.0.1 localhost " > /etc/hosts

apt update && apt upgrade -y && apt install vim  -y

cp /etc/apt/sources.list /etc/apt/sources.list_back
```

![image-20260519162041752](./pic/image-20260519162041752.png)

* 配置下载源,将/etc/apt/sources.list中的内容修改为下方的下载源

~~~bash
vim /etc/apt/sources.list
~~~

```sh
deb https://mirrors.aliyun.com/ubuntu-ports/ noble main restricted universe multiverse
deb-src https://mirrors.aliyun.com/ubuntu-ports/ noble main restricted universe multiverse

deb https://mirrors.aliyun.com/ubuntu-ports/ noble-security main restricted universe multiverse
deb-src https://mirrors.aliyun.com/ubuntu-ports/ noble-security main restricted universe multiverse

deb https://mirrors.aliyun.com/ubuntu-ports/ noble-updates main restricted universe multiverse
deb-src https://mirrors.aliyun.com/ubuntu-ports/ noble-updates main restricted universe multiverse

deb https://mirrors.aliyun.com/ubuntu-ports/ noble-backports main restricted universe multiverse
deb-src https://mirrors.aliyun.com/ubuntu-ports/ noble-backports main restricted universe multiverse
```

* 更新并下载依赖软件

```sh
sed -i 's|https://mirrors.aliyun.com|http://mirrors.aliyun.com|g' /etc/apt/sources.list

# 更新源（HTTP 模式应能成功）
apt clean && apt update
# 安装证书包
apt install -y ca-certificates

update-ca-certificates --fresh
```

![image-20260519162119814](./pic/image-20260519162119814.png)

~~~bash
sed -i 's|http://mirrors.aliyun.com|https://mirrors.aliyun.com|g' /etc/apt/sources.list
apt update &&  apt upgrade -y && apt-get install -y init udev fbset sudo nano kmod net-tools ethtool ifupdown rsyslog htop iputils-ping ssh resolvconf v4l-utils  wpasupplicant nfs-common busybox openbsd-inetd telnetd   network-manager nfs-kernel-server && apt-get install -y  alsa-utils python3-opencv ffmpeg

ln -s lib lib64
~~~

![image-20260519162223068](./pic/image-20260519162223068.png)

* 新增用户，并配置相关文件的权限

```sh
apt-get install -y openssh-server sudo

useradd -ms /bin/bash -G adm,sudo zsks

echo "zsks:zsks" | chpasswd

cp -n /root/.bashrc /root/.profile /home/zsks/

chown zsks:zsks /home/zsks/.bashrc /home/zsks/.profile

chmod 644 /home/zsks/.bashrc /home/zsks/.profile

chown root:root /usr/bin/sudo

chmod 4755 /usr/bin/sudo

chown -R root:root /etc/sudoers.d

chown root:root /etc/sudoers

passwd root
#输出密码：root
passwd  zsks
#输入密码：zsks
apt-get clean
```

* 创建一个/usr/lib/systemd/system/autorun.service服务，并把下面的内容复制进去

~~~bash
vi /usr/lib/systemd/system/autorun.service
~~~

```sh
#start
[Unit]
Description=Setup hisilicon platform environment
#Before=lightdm.service
After=NetworkManager.service

[Service]
Type=forking
ExecStart=/usr/bin/zsks_autorun.sh

[Install]
WantedBy=multi-user.target
#end
```

![image-20260507203625817](pic/image-20260507203625817.png)

* 创建一个/usr/bin/zsks_autorun.sh脚本，并把下面的内容复制进去

~~~bash
vi /usr/bin/zsks_autorun.sh
~~~

```sh
#!/bin/bash

if [ ! -f /.rootfs_resized ]; then
    echo "[INFO] 首次启动：尝试扩展根文件系统..."
    
    if [ -b /dev/mmcblk0p3 ]; then
        # 执行扩容（在线）
        if resize2fs /dev/mmcblk0p3 >/tmp/resize2fs.log 2>&1; then
            echo "[INFO] 根文件系统扩展成功"
            touch /.rootfs_resized && sync
        else
            echo "[WARN] resize2fs 失败，见 /tmp/resize2fs.log"
        fi
    else
        echo "[WARN] /dev/mmcblk0p3 不存在，跳过扩容"
    fi
fi

cd /ko
bash load_ss928v100_ubuntu -i
ss928_fb_tool &
ldconfig
```

![image-20260519165201502](./pic/image-20260519165201502.png)

* 添加libcamera配置

~~~bash
# 创建 libcamera 环境变量配置文件
echo 'export LIBCAMERA_IPA_MODULE_PATH=/usr/lib/libcamera/ipa' > /etc/profile.d/libcamera.sh
chmod +x /etc/profile.d/libcamera.sh

# 将 zsks 用户加入 video 用户组
usermod -aG video zsks

# 创建 udev 规则，开放摄像头设备权限
cat <<EOF > /etc/udev/rules.d/99-camera-perm.rules
SUBSYSTEM=="media", GROUP="video", MODE="0660"
SUBSYSTEM=="video4linux", GROUP="video", MODE="0660"
EOF

# 4. 确保 udev 服务开机自启
systemctl enable systemd-udevd
~~~

![image-20260519165326164](./pic/image-20260519165326164.png)

![image-20260519165300704](./pic/image-20260519165300704.png)

* 启动服务

```sh
chmod 777 /usr/bin/zsks_autorun.sh

systemctl enable autorun.service
```

#### 步骤4：退出Ubuntu虚拟环境

* 在编译服务器的命令行终端，执行下面的命令，退出Ubuntu虚拟环境，并卸载刚挂载的文件目录。

```sh
exit

sudo umount rootfs_nodesktop/proc

sudo umount rootfs_nodesktop/sys

sudo umount rootfs_nodesktop/dev/pts

sudo umount rootfs_nodesktop/dev
```

#### 步骤5：拷贝依赖至文件系统

* 在服务器的命令行执行下面的命令，拷贝ko、so、可执行文件至文件系统
* 注意：可参考[链接](https://gitee.com/HiSpark/pegasus/blob/master/vendor/zsks/docs/gcc/libcamera/README.md)获取制作libcamera_install的方法。

```sh
cp ~/pegasus/platform/ss928v100_gcc/smp/a55_linux/mpp/out/lib/*  rootfs_nodesktop/usr/lib/ -rf

cp ~/pegasus/platform/ss928v100_gcc/smp/a55_linux/mpp/out/ko   rootfs_nodesktop/ -rf

cp ~/pegasus/vendor/zsks/patch/gcc/load_ss928v100_ubuntu  rootfs_nodesktop/ko/

# 1. 拷贝 libcamera 的库文件 (.so)
cp ~/libcamera_install/lib/* rootfs_nodesktop/usr/lib/ -rf

# 2. 拷贝 libcamera 的可执行文件 (bin)
cp ~/libcamera_install/bin/* rootfs_nodesktop/usr/bin/ -rf

#3.赋予 cam 及相关工具可执行权限
chmod +x rootfs_nodesktop/usr/bin/cam
chmod +x rootfs_nodesktop/usr/bin/libcamera-*
```

#### 步骤6、打包文件系统

* 在服务器的命令行执行下面的命令，将rootfs打包成文件系统
* 注意：本文的路径可能与你的不同，请自行修改调整

```sh
# 备注:(4194304 = 2G*1024 *1024 * 1024 / 512)
dd if=/dev/zero of=rootfs_nodesk.img bs=512 count=4194304
# 下面的命令都一致
mkfs.ext4 rootfs_nodesk.img

mkdir rootfs_ubuntu24.04_nodesktop

sudo mount rootfs_nodesk.img rootfs_ubuntu24.04_nodesktop

cp -a rootfs_nodesktop/* rootfs_ubuntu24.04_nodesktop/

sync

umount rootfs_ubuntu24.04_nodesktop
```

## 4、烧录系统镜像

* 使用[ToolPlatform工具](https://gitee.com/link?target=https%3A%2F%2Fhispark-obs.obs.cn-east-3.myhuaweicloud.com%2FToolPlatform-1.0.11-win32-x86_64.zip)烧录镜像，请自行下载并解压ToolPlatform工具压缩包，并双击打开ToolPlatform.exe

  * 使用网线将开发板与你的工作电脑进行直连。并确保在自己电脑能够看到对应的以太网卡。

  ![image-20260507172930256](pic/image-20260507172930256.png)

  * 使用USB转type-c线，将type-c口接入开发板的debug口，USB口接入电脑的USB口，确保电脑的设备管理器能够识别到对应的串口号。

  ![image-20260507172953359](pic/image-20260507172953359.png)

  * 具体接线方式如下所示：

![image-20260507173013297](pic/image-20260507173013297.png)

* 将服务器~/pegasus/platform/ss928v100_gcc/osdrv/pub/ss928v100_emmc_image_glibc中的u-boot.bin、uImage_ss928v100,复制到 pegasus/os/Ubuntu文件夹中。然后点击烧写eMMC，点击浏览按钮把xml打开，此时就会把所有镜像文件导入到toolplatform。点击左上角的刷新按钮，把串口配置为开发板所对应的串口号，服务器IP选择为开发板在电脑生成的网卡IP地址（如果没有自己手动配置一个）。

![image-20260508175020388](pic/image-20260508175020388.png)

* 第一次烧写完成后，需要配置bootargs，脚本如下

```sh
env default -a;

setenv bootargs 'mem=1024M console=ttyAMA0,115200 clk_ignore_unused rw rootwait root=/dev/mmcblk0p3 rootfstype=ext4 blkdevparts=mmcblk0:1M(u-boot.bin),16M(uImage_ss928v100),-(rootfs.img)';
setenv bootcmd 'mmc read 0 0x42000000 0x800 0x8000; bootm 0x42000000';
setenv bootdelay 1;
saveenv;
re
```



