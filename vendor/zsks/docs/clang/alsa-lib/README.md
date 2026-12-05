# alsa-lib移植

- alsa-lib 是 Linux 系统中处理音频的核心组件。
  alsa-lib：音频功能的底层基础
  它是 ALSA（Advanced Linux Sound Architecture，高级 Linux 声音架构）的核心库，主要作用是提供统一的音频硬件接口。
  核心功能：封装了与声卡硬件交互的复杂逻辑，向上层应用程序提供标准化的 API（如 C 语言接口），让开发者无需直接操作硬件驱动，就能实现音频播放、录音等功能。
  包含内容：主要生成动态链接库（如 libasound.so），是所有基于 ALSA 的程序的依赖基础；附带少量示例工具（如 aserver，一个简单的音频服务器 demo）。

## 1、软硬件环境

- 开发板：zsks-hi3403开发板
- 交叉编译工具链：OHOS (dev) clang version 15.0.4
- 编译链路径：/root/pegasus/os/OpenHarmony/prebuilts/clang/ohos/linux-x86_64/llvm/bin
- python版本：Python-3.13.2
- 移植的alsa-lib版本：alsa-lib-1.1.7

## 2、交叉编译alsa-lib

### 步骤1：获取源码

- 在服务器的命令行，分步执行下面的命令，下载alsa-lib-1.1.7源码

```bash
# （可根据需要替换版本号）
wget https://www.alsa-project.org/files/pub/lib/alsa-lib-1.1.7.tar.bz2

# 解压源码包
tar -xjvf alsa-lib-1.1.7.tar.bz2
rm alsa-lib-1.1.7.tar.bz2

# 进入源码目录
cd alsa-lib-1.1.7
```



### 步骤2：配置环境变量

- 在服务器的命令行分步执行下面的命令，配置环境变量

~~~bash
export SYSROOT=/root/pegasus/os/OpenHarmony/out/hispark_aifly/ipcamera_hispark_aifly_linux/sysroot
export CC=/root/pegasus/os/OpenHarmony/prebuilts/clang/ohos/linux-x86_64/llvm/bin/aarch64-unknown-linux-ohos-clang
export CXX=/root/pegasus/os/OpenHarmony/prebuilts/clang/ohos/linux-x86_64/llvm/bin/aarch64-unknown-linux-ohos-clang++
export AR=/root/pegasus/os/OpenHarmony/prebuilts/clang/ohos/linux-x86_64/llvm/bin/llvm-ar            
export RANLIB=/root/pegasus/os/OpenHarmony/prebuilts/clang/ohos/linux-x86_64/llvm/bin/llvm-ranlib       
export CFLAGS="--sysroot=$SYSROOT"
export CXXFLAGS="--sysroot=$SYSROOT"
export LDFLAGS="--sysroot=$SYSROOT"
~~~

- 在服务器的命令执行下面的命令，更新config文件

```sh
#核心原因是config.sub和config.guess脚本版本过旧，先移除
rm -rf config.sub config.guess

# 下载 config.sub
wget -O config.sub https://git.savannah.gnu.org/cgit/config.git/plain/config.sub

# 下载 config.guess
wget -O config.guess https://git.savannah.gnu.org/cgit/config.git/plain/config.guess

#检查更新后是否有支持ohos
grep -i "ohos" config.sub
```

![image-20251017172849064](pic/image-20251017172849064-20260309151259-20nh4ii.png)

- 修改include/global.h，在头文件中添加如下内容

```c
#ifndef __STRING
#define __STRING(x) __XSTRING(x)
#define __XSTRING(x) #x
#endif
```

![image-20251214140220414](pic/image-20251214140220414-20260309151259-d6vxzjs.png)

### 步骤3：配置命令

- 服务器的命令行执行下面的命令，进行meson的构建。

```bash
./configure \
    --host=aarch64-linux-ohos \
    --prefix=/usr \
    --enable-shared \
    --disable-static \
    --disable-python \
    --with-pic \
    --disable-alisp \
    --disable-old-symbols \
    CC=/root/pegasus/os/OpenHarmony/prebuilts/clang/ohos/linux-x86_64/llvm/bin/aarch64-unknown-linux-ohos-clang
```



### 步骤4：编译安装

- 服务器的命令行执行下面的命令，进行alsa-lib的编译和安装

~~~bash
make -j$(nproc) 2>&1 | tee make_output.log

mkdir install

make DESTDIR=/root/pegasus/vendor/opensource/alsa-lib-1.1.7/install install
~~~

- 编译成功后，会在install目录下生成下面的文件

![image-20251214132742931](pic/image-20251214132742931-20260309151259-o322dgz.png)

## 3、交叉编译alsa-util

### 步骤1：下载源码

* 在服务器的命令行，分步执行下面的命令，下载alsa-utils-1.1.7源码

```sh
cd ../

# 下载与 alsa-lib 1.1.7 匹配的版本（推荐 1.1.7）
wget https://www.alsa-project.org/files/pub/utils/alsa-utils-1.1.7.tar.bz2

# 解压
tar -xjvf alsa-utils-1.1.7.tar.bz2
rm alsa-utils-1.1.7.tar.bz2

# 进入源码目录
cd alsa-utils-1.1.7
```

- 在服务器的命令行分步执行下面的命令，配置环境变量

~~~bash
export SYSROOT=/root/pegasus/os/OpenHarmony/out/hispark_aifly/ipcamera_hispark_aifly_linux/sysroot
export TOOLCHAIN=/root/pegasus/os/OpenHarmony/prebuilts/clang/ohos/linux-x86_64/llvm/bin
export ALSA_LIB_DIR=/root/pegasus/vendor/opensource/alsa-lib-1.1.7/install/usr

export CC=$TOOLCHAIN/aarch64-unknown-linux-ohos-clang
export CXX=$TOOLCHAIN/aarch64-unknown-linux-ohos-clang++
export AR=$TOOLCHAIN/llvm-ar
export RANLIB=$TOOLCHAIN/llvm-ranlib

export CFLAGS="--sysroot=$SYSROOT -fPIC -I$ALSA_LIB_DIR/include"
export LDFLAGS="--sysroot=$SYSROOT -L$ALSA_LIB_DIR/lib -Wl,-rpath=/data/alsa-lib/lib"
export PKG_CONFIG_LIBDIR=$ALSA_LIB_DIR/lib/pkgconfig
~~~

- 在服务器的命令执行下面的命令，更新config文件

```sh
#核心原因是config.sub和config.guess脚本版本过旧，先移除
rm -rf config.sub config.guess

# 下载 config.sub
wget -O config.sub https://git.savannah.gnu.org/cgit/config.git/plain/config.sub

# 下载 config.guess
wget -O config.guess https://git.savannah.gnu.org/cgit/config.git/plain/config.guess

#检查更新后是否有支持ohos
grep -i "ohos" config.sub
```

![image-20260428090349855](pic/image-20260428090349855.png)

### 步骤2：配置命令

- 服务器的命令行执行下面的命令，进行meson的构建。

```bash
./configure \
    --host=aarch64-linux-ohos \
    --build=x86_64-pc-linux-gnu \
    --prefix=/usr \
    --with-alsa-prefix=$ALSA_LIB_DIR \
    --with-alsa-inc-prefix=$ALSA_LIB_DIR/include \
    --disable-nls \
    --disable-alsatest \
    --disable-bat \
    --disable-rst2man \
    --disable-xmlto \
    --disable-alsamixer \
    CC="$CC" \
    CFLAGS="$CFLAGS" \
    LDFLAGS="$LDFLAGS" \
    PKG_CONFIG_LIBDIR="$PKG_CONFIG_LIBDIR"
```



### 步骤3：编译安装

- 服务器的命令行执行下面的命令，进行alsa-utils的编译和安装

~~~bash
make -j$(nproc) 2>&1 | tee make_output.log

mkdir install

make DESTDIR=/root/pegasus/vendor/opensource/alsa-utils-1.1.7/install install
~~~

- 编译成功后，会在install目录下生成下面的文件

![image-20251214132751615](pic/image-20251214132751615-20260309151259-k7fxynk.png)

## 4、板端测试

### 4.1 NFS 共享

- nfs配置可参考参考链接：

~~~bash
https://blog.csdn.net/weixin_34326429/article/details/92163791
~~~

### 4.2 挂载NFS

- 将第2章步骤4和第3章步骤3 生成的install文件下载到本地，然后拷贝到NFS的目录下
- 在开发板的命令行终端执行下面的命令，配置IP地址，并进行NFS挂载

~~~bash
ifconfig eth0 192.168.137.0 netmask 255.255.252.0
route add default gw  192.168.137.1
mount -o nolock,addr=192.168.137.1 -t nfs 192.168.137.1:/nfs /mnt
cp /mnt/alsa_install  /userdate/ -rf
~~~

### 4.3 配置环境变量

- 在开发板的命令行执行下面的命令，配置alsa的环境变量

```bash
export PATH=/mnt/alsa_install/bin:$PATH
export LD_LIBRARY_PATH=/mnt/alsa_install/lib:$LD_LIBRARY_PATH
export ALSA_CONFIG_PATH=/mnt/alsa_install/share/alsa/alsa.conf:/mnt/alsa_install/share/alsa/cards/aliases.conf:/mnt/alsa_install/share/alsa/pcm/default.conf
```

### 4.4 alsa测试

- 在开发板的命令行执行下面的命令，查看/dev/snd设备，并使用aplay工具查看声卡设备

```sh
cd /mnt/alsa_install/bin

chmod +x *

./aplay --version

ls /dev/snd/
```

![image-20251214143722367](pic/image-20251214143722367-20260309151259-gliflkm.png)

