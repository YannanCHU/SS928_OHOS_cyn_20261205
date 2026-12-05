# alsa-lib移植

* alsa-lib 是 Linux 系统中处理音频的核心组件。
  alsa-lib：音频功能的底层基础
  它是 ALSA（Advanced Linux Sound Architecture，高级 Linux 声音架构）的核心库，主要作用是提供统一的音频硬件接口。
  核心功能：封装了与声卡硬件交互的复杂逻辑，向上层应用程序提供标准化的 API（如 C 语言接口），让开发者无需直接操作硬件驱动，就能实现音频播放、录音等功能。
  包含内容：主要生成动态链接库（如 libasound.so），是所有基于 ALSA 的程序的依赖基础；附带少量示例工具（如 aserver，一个简单的音频服务器 demo）。

## 1、软硬件环境

* 开发板：
* 交叉编译工具链：openEuler aarch64 GCC（`aarch64-openeuler-linux-gnu-gcc`）
* 编译链路径：`/home/gmy/openeuler/openeuler_gcc_arm64le/bin`（根据实际修改）
* 移植的alsa-lib版本：alsa-lib-1.1.7

## 2、交叉编译alsa-lib

### 步骤1：获取源码

* 在服务器的命令行，分步执行下面的命令，下载alsa-lib-1.1.7源码

~~~bash
# 下载源码包
wget https://www.alsa-project.org/files/pub/lib/alsa-lib-1.1.7.tar.bz2

# 解压并清理
tar -xjvf alsa-lib-1.1.7.tar.bz2
rm alsa-lib-1.1.7.tar.bz2

# 进入源码目录
cd alsa-lib-1.1.7
~~~



### 步骤2：配置环境变量

* 在服务器的命令行分步执行下面的命令，配置环境变量（根据实际修改）

~~~bash
# 设置工具链路径
export TOOLCHAIN_BIN="/home/gmy/openeuler/openeuler_gcc_arm64le/bin"
export CROSS_PREFIX="aarch64-openeuler-linux-gnu"

# 自动获取 sysroot，若工具链不支持则使用默认路径
export SYSROOT="$(${TOOLCHAIN_BIN}/${CROSS_PREFIX}-gcc --print-sysroot 2>/dev/null || echo '/home/gmy/openeuler/openeuler_gcc_arm64le/aarch64-openeuler-linux-gnu/sysroot')"

# 设置编译器路径
export CC="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-gcc"
export CXX="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-g++"
export AR="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-ar"
export RANLIB="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-ranlib"
export STRIP="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-strip"

# 设置编译和链接参数
export CFLAGS="--sysroot=${SYSROOT} -fPIC"
export CXXFLAGS="--sysroot=${SYSROOT} -fPIC"
export LDFLAGS="--sysroot=${SYSROOT}"

# 更新过时的 config 脚本 (解决 configure 时的 host 检测失败问题)
rm -f config.sub config.guess
wget -O config.sub 'https://git.savannah.gnu.org/cgit/config.git/plain/config.sub'
wget -O config.guess 'https://git.savannah.gnu.org/cgit/config.git/plain/config.guess'
~~~



* 如果源码包自带的 `config.sub/config.guess` 过旧导致 `--host` 识别失败，可用下面方式更新（可选）

```sh
#核心原因是config.sub和config.guess脚本版本过旧，先移除
rm -rf config.sub config.guess

# 下载 config.sub
wget -O config.sub https://git.savannah.gnu.org/cgit/config.git/plain/config.sub

# 下载 config.guess
wget -O config.guess https://git.savannah.gnu.org/cgit/config.git/plain/config.guess
```

![image-20251017172824538](pic/image-20251017172824538.png)

![image-20251017172849064](pic/image-20251017172849064.png)

### 步骤3：配置命令

* 服务器的命令行执行下面的命令，进行meson的构建。

~~~bash
# 配置选项
./configure \
    --host=${CROSS_PREFIX} \
    --prefix="$PWD/install" \
    --enable-shared \
    --disable-static \
    --disable-python \
    --with-pic \
    --disable-alisp \
    --disable-old-symbols \
    CC="${CC}" \
    --build=x86_64-linux-gnu 
~~~



![image-20260429152829216](./pic/image-20260429152829216.png)

### 步骤4：编译安装

* 服务器的命令行执行下面的命令，进行alsa-lib的编译和安装

~~~bash
# 编译并记录日志
make -j$(nproc) 2>&1 | tee make_output.log

# 安装
make install 2>&1 | tee install_output.log
~~~

**验证**：编译成功后，你应该能在 `$PWD/install` 目录下看到 `lib` 和 `include` 文件夹，其中包含 `libasound.so` 等文件。

![image-20260429152915220](./pic/image-20260429152915220.png)

## 3.交叉编译alsa-util

### 步骤 1：获取并解压源码

~~~bash
cd ../

# 下载与 alsa-lib 1.1.7 匹配的版本（推荐 1.1.7）
wget https://www.alsa-project.org/files/pub/utils/alsa-utils-1.1.7.tar.bz2

# 解压
tar -xjvf alsa-utils-1.1.7.tar.bz2
rm alsa-utils-1.1.7.tar.bz2

# 进入源码目录
cd alsa-utils-1.1.7
~~~

在服务器的命令执行下面的命令，更新config文件

~~~bash
#核心原因是config.sub和config.guess脚本版本过旧，先移除
rm -rf config.sub config.guess

# 下载 config.sub
wget -O config.sub https://git.savannah.gnu.org/cgit/config.git/plain/config.sub

# 下载 config.guess
wget -O config.guess https://git.savannah.gnu.org/cgit/config.git/plain/config.guess
~~~



### **步骤 2：配置编译选项**

根据实际路径修改

~~~bash
./configure \
--host=aarch64-openeuler-linux-gnu \
--build=x86_64-pc-linux-gnu \
--prefix="$PWD/install" \
--with-alsa-inc-prefix="/home/gmy/pegasus/vendor/opensource/alsa-lib-1.1.7/install/include" \
--with-alsa-prefix="/home/gmy/pegasus/vendor/opensource/alsa-lib-1.1.7/install/lib" \
--disable-nls \
--disable-alsatest \
--disable-bat \
--disable-rst2man \
--disable-xmlto \
--disable-alsamixer \
--disable-systemd \
--with-systemdsystemunitdir="$PWD/install/systemd" \
--with-udev-rules-dir="$PWD/install/udev-rules" \
CC=aarch64-openeuler-linux-gnu-gcc
~~~

### 步骤 3：编译与安装

~~~bash
# 编译并记录日志
make -j$(nproc) 2>&1 | tee make_output.log

# 安装
make install 2>&1 | tee install_output.log
~~~

![image-20260430104539892](./pic/image-20260430104539892.png)

## 4、板端测试

### 4.1 编译代码

* 将下面的代码复制到alsa_test.c中，在服务器上编译，得到可执行文件后放到板端执行。

~~~bash
#include <stdio.h>
#include <alsa/asoundlib.h>

int main() {
    int ret;
    snd_pcm_t *handle;  // PCM设备句柄
    snd_pcm_hw_params_t *params;  // 硬件参数结构体

    // 1. 打开PCM播放设备（默认设备）
    ret = snd_pcm_open(&handle, "default", SND_PCM_STREAM_PLAYBACK, 0);
    if (ret < 0) {
        fprintf(stderr, "无法打开PCM设备: %s\n", snd_strerror(ret));
        return 1;
    }

    // 2. 初始化硬件参数
    snd_pcm_hw_params_alloca(&params);
    snd_pcm_hw_params_any(handle, params);

    // 设置参数： interleaved模式、采样格式（16位小端）、声道（双声道）
    snd_pcm_hw_params_set_access(handle, params, SND_PCM_ACCESS_RW_INTERLEAVED);
    snd_pcm_hw_params_set_format(handle, params, SND_PCM_FORMAT_S16_LE);
    snd_pcm_hw_params_set_channels(handle, params, 2);

    // 设置采样率（44.1kHz）
    unsigned int val = 44100;
    snd_pcm_hw_params_set_rate_near(handle, params, &val, NULL);

    // 应用参数
    ret = snd_pcm_hw_params(handle, params);
    if (ret < 0) {
        fprintf(stderr, "无法设置PCM参数: %s\n", snd_strerror(ret));
        snd_pcm_close(handle);
        return 1;
    }

    // 3. 生成简单的正弦波音频数据（测试播放）
    short buffer[1024];
    for (int i = 0; i < 1024; i++) {
        buffer[i] = 32767 * sin(2 * 3.1415926 * 440 * i / 44100);  // 440Hz正弦波
    }

    // 4. 播放音频（写入PCM设备）
    ret = snd_pcm_writei(handle, buffer, 1024);
    if (ret < 0) {
        // 处理欠载错误（可尝试恢复）
        ret = snd_pcm_recover(handle, ret, 0);
        if (ret < 0) {
            fprintf(stderr, "播放失败: %s\n", snd_strerror(ret));
            snd_pcm_close(handle);
            return 1;
        }
    }

    // 5. 关闭设备
    snd_pcm_drain(handle);  // 等待播放完成
    snd_pcm_close(handle);
    printf("测试完成：正弦波播放成功\n");
    return 0;
}
~~~

* 在服务器的命令行执行下面的命令，编译该代码
* 注意：这里的决定路径请根据自己服务器的实际情况进行填写

~~~bash
${TOOLCHAIN_BIN}/${CROSS_PREFIX}-gcc alsa_test.c -o alsa_test -lasound \
--sysroot="${SYSROOT}" \
-L "${SYSROOT}/usr/lib" \
-L "${SYSROOT}/lib" \
-I/home/openharmony/pegasus/vendor/opensource/alsa-lib-1.1.7/install/include \
-L/home/openharmony/pegasus/vendor/opensource/alsa-lib-1.1.7/install/lib 
~~~

![image-20251017174647517](pic/image-20251017174647517.png)

### 4.2 NFS 共享

* nfs配置可参考参考链接：

~~~bash
https://blog.csdn.net/weixin_34326429/article/details/92163791
~~~

### 4.3 挂载NFS

* 将第2章步骤4生成的install文件下载到本地（我这里是把install重命名为alsa_install了），然后拷贝到NFS的目录下
* 再将3.1节编译生成的alsa_test下载到本地，然后拷贝到NFS的目录下

* 在开发板的命令行终端执行下面的命令，配置IP地址，并进行NFS挂载

~~~bash
ifconfig eth0 192.168.137.0 netmask 255.255.252.0
route add default gw  192.168.137.1
mount -o nolock,addr=192.168.137.1 -t nfs 192.168.137.1:/nfs /mnt
~~~

### 4.4 配置环境变量 

* 在开发板的命令行执行下面的命令，配置alsa的环境变量

~~~bash
export PATH=/mnt/alsa_install/bin:$PATH
export LD_LIBRARY_PATH=/mnt/alsa_install/lib:$LD_LIBRARY_PATH
export ALSA_CONFIG_PATH=/mnt/alsa_install/share/alsa/alsa.conf:/mnt/alsa_install/share/alsa/cards/aliases.conf:/mnt/alsa_install/share/alsa/pcm/default.conf
~~~

~~~bash
chmod +x ./alsa_test
./alsa_test
~~~

### 4.5alsa-util测试

~~~bash
cd /mnt/alsa_install/bin

chmod +x *

./aplay --version

ls /dev/snd/
~~~

![image-20260430104651585](./pic/image-20260430104651585.png)

