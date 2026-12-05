# libv4l2移植

**核心说明**：
`libv4l2` 是 Video4Linux2 (V4L2) API 的封装库，它简化了 Linux 下视频设备（如摄像头）的编程。它提供了 `v4l2-ctl` 工具和用户态 API，能够自动处理像素格式转换，极大地方便了摄像头应用的开发。

## 1、软硬件环境

* 开发板：
* 交叉编译工具链：openEuler aarch64 GCC（`aarch64-openeuler-linux-gnu-gcc`）
* 编译链路径：`/root/openeuler_gcc_arm64le/bin`   （根据自己的路径来）
* python版本：Python-3.13.2
* 移植的libv4l2版本：1.33

## 2、交叉编译libv4l2

### 步骤1：获取源码

* 在服务器的命令行，分步执行下面的命令，下载v4l-utils源码

~~~bash
# 1. 克隆源码
git clone https://git.linuxtv.org/v4l-utils.git
cd v4l-utils

# 下载meson和ninja依赖
sudo apt update
sudo apt install -y meson ninja-build

pip3 install --upgrade "meson>=0.60.0" "ninja"
~~~

### 步骤2：创建交叉编译配置文件

* 在v4l-utils目录下创建一个 `pkg-config-openeuler.sh` 文件，把下面的内容复制进去并保存
* (这里使用实际测试通过的 pkg-config 包装脚本和 cross-file)

```sh
#!/bin/sh
set -eu

# 1. 工具链路径
TOOLCHAIN_BIN="/root/openeuler_gcc_arm64le/bin"
CROSS_PREFIX="aarch64-openeuler-linux-gnu"

# 2. 获取 Sysroot
SYSROOT="$(${TOOLCHAIN_BIN}/${CROSS_PREFIX}-gcc --print-sysroot 2>/dev/null || true)"
if [ -z "$SYSROOT" ]; then
    SYSROOT="/root/openeuler_gcc_arm64le/aarch64-openeuler-linux-gnu/sysroot"
fi

export PKG_CONFIG_SYSROOT_DIR="$SYSROOT"
export PKG_CONFIG_LIBDIR="$SYSROOT/usr/lib/pkgconfig:$SYSROOT/usr/share/pkgconfig"
export PKG_CONFIG_PATH=""

# 4. 执行真正的 pkg-config
exec /usr/bin/pkg-config "$@"
```

* 赋予可执行权限

```sh
chmod +x pkg-config-openeuler.sh
```

* 在v4l-utils目录下创建一个hisi-cross.txt文件，把下面的内容复制进去并保存。**（记得修改为实际路径）**

~~~bash
[binaries]
c = '/root/openeuler_gcc_arm64le/bin/aarch64-openeuler-linux-gnu-gcc'
cpp = '/root/openeuler_gcc_arm64le/bin/aarch64-openeuler-linux-gnu-g++'
ar = '/root/openeuler_gcc_arm64le/bin/aarch64-openeuler-linux-gnu-ar'
ranlib = '/root/openeuler_gcc_arm64le/bin/aarch64-openeuler-linux-gnu-ranlib'
strip = '/root/openeuler_gcc_arm64le/bin/aarch64-openeuler-linux-gnu-strip'
ld = '/root/openeuler_gcc_arm64le/bin/aarch64-openeuler-linux-gnu-ld'
pkg-config = '/root/opensource/v4l-utils/pkg-config-openeuler.sh'

[built-in options]
c_args = ['--sysroot=/root/openeuler_gcc_arm64le/aarch64-openeuler-linux-gnu/sysroot', '-I../include', '-I../lib/include', '-I../utils/libv4l2util', '-I/root/openeuler_gcc_arm64le/aarch64-openeuler-linux-gnu/sysroot/usr/include']
cpp_args = ['--sysroot=/root/openeuler_gcc_arm64le/aarch64-openeuler-linux-gnu/sysroot', '-I../include', '-I../lib/include', '-I../utils/libv4l2util', '-I/root/openeuler_gcc_arm64le/aarch64-openeuler-linux-gnu/sysroot/usr/include']
c_link_args = ['--sysroot=/root/openeuler_gcc_arm64le/aarch64-openeuler-linux-gnu/sysroot', '-L/root/openeuler_gcc_arm64le/aarch64-openeuler-linux-gnu/sysroot/usr/lib', '-L/root/openeuler_gcc_arm64le/aarch64-openeuler-linux-gnu/sysroot/lib']
cpp_link_args = ['--sysroot=/root/openeuler_gcc_arm64le/aarch64-openeuler-linux-gnu/sysroot', '-L/root/openeuler_gcc_arm64le/aarch64-openeuler-linux-gnu/sysroot/usr/lib', '-L/root/openeuler_gcc_arm64le/aarch64-openeuler-linux-gnu/sysroot/lib']

[host_machine]
system = 'linux'
cpu_family = 'aarch64'
cpu = 'aarch64'
endian = 'little'
~~~

### 步骤3：meson构建 

* 在服务器的命令行执行下面的命令，进行meson的构建。
* 注意：如果你之前有参考过numpy或者opencv的移植文档，这里需要退出虚拟环境（source ~/.bashrc）。

~~~bash
cd ../
cd v4l-utils
~~~

进入到v4l-utils的录下

~~~bash
#根据具体目录进行修改
# 2. Meson 构建
meson setup build \
    --cross-file hisi-cross.txt \
    --prefix /root/pegasus/vendor/opensource/v4l-utils/install \
    -Ddoxygen-doc=disabled \
    -Dudevdir=lib/udev \
    -Djpeg=disabled \
    -Dgconv=disabled

# 3. 编译
ninja -C build

# 4. 安装
ninja -C build install
~~~



**验证**：编译成功后，检查 `ls install/bin/v4l2-ctl` 等可执行文件是否存在。

~~~bash
ls install/bin/
file install/bin/v4l2-ctl
~~~

![image-20260429150112021](./pic/image-20260429150112021.png)

## 3.测试

### 3.1 NFS 共享

* nfs配置可参考参考链接：

~~~bash
https://blog.csdn.net/weixin_34326429/article/details/92163791
~~~

### 3.2 挂载NFS

* 在开发板的命令行终端执行下面的命令，配置IP地址，并进行NFS挂载（修改成实际的地址）

~~~bash
ifconfig eth0 192.168.137.0 netmask 255.255.252.0
route add default gw  192.168.137.1
mount -o nolock,addr=192.168.137.1 -t nfs 192.168.137.1:/nfs /mnt
~~~

### 3.3 配置环境变量 

* 将第2章步骤4生成的install文件下载到本地

* 为了区分，我将install文件名改为libv4l2_install

* 在开发板的命令行终端执行下面的命令，配置环境变量

* 将libv4l2_install 放到/root/zsks下（根据实际路径修改）

  ![image-20260429150929275](./pic/image-20260429150929275.png)

~~~bash
export PATH=/root/zsks/libv4l2_install/bin:$PATH
export LD_LIBRARY_PATH=/root/zsks/libv4l2_install/lib:$LD_LIBRARY_PATH
chmod +x /root/zsks/libv4l2_install/bin/v4l2-ctl
~~~

### 3.4测试

#### 3.4.1 测试v4l2-ctl工具 

* 测试列出所有设备

~~~bash
v4l2-ctl --list-devices
~~~

![image-20260429151204024](./pic/image-20260429151204024.png)

* 测试查看usb摄像头支持的图像格式和分辨率

~~~bash
v4l2-ctl -d /dev/video0 --list-formats-ext
~~~

![image-20260429151231359](./pic/image-20260429151231359.png)

* 测试采集一帧图像

~~~bash
v4l2-ctl -d /dev/video0 \
  --set-fmt-video=width=1920,height=1080,pixelformat=MJPG \
  --stream-mmap \
  --stream-count=1 \
  --stream-to=v4l2test.jpg
~~~

![image-20260429151321309](./pic/image-20260429151321309.png)

#### 3.4.2 接口调用demo

* 把下面的内容复制到test_libv4l2.c中，在服务器上编译，得到可执行文件后放到板端执行。

~~~bash
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/videodev2.h>
#include <libv4l2.h>

int main(int argc, char *argv[]) {
    int fd;
    char *dev_name = "/dev/video0";  // 默认视频设备
    struct v4l2_capability cap;
    struct v4l2_format fmt;
    struct v4l2_buffer buf;
    struct v4l2_requestbuffers req;  // 新增：用于请求缓冲区
    void *buffer;

    if (argc > 1) {
        dev_name = argv[1];
    }

    printf("测试libv4l2是否正常工作...\n");
    printf("尝试打开视频设备: %s\n", dev_name);

    // 打开视频设备
    fd = v4l2_open(dev_name, O_RDWR | O_NONBLOCK, 0);
    if (fd < 0) {
        perror("无法打开视频设备");
        return EXIT_FAILURE;
    }
    printf("成功打开视频设备\n");

    // 查询设备能力
    if (v4l2_ioctl(fd, VIDIOC_QUERYCAP, &cap) < 0) {
        perror("无法查询设备能力");
        v4l2_close(fd);
        return EXIT_FAILURE;
    }
    printf("设备信息:\n");
    printf("  名称: %s\n", cap.card);
    printf("  驱动: %s\n", cap.driver);
    printf("  总线: %s\n", cap.bus_info);

    // 检查是否支持视频捕获和流式IO
    if (!(cap.capabilities & V4L2_CAP_VIDEO_CAPTURE)) {
        fprintf(stderr, "设备不支持视频捕获\n");
        v4l2_close(fd);
        return EXIT_FAILURE;
    }
    if (!(cap.capabilities & V4L2_CAP_STREAMING)) {
        fprintf(stderr, "设备不支持流式IO\n");
        v4l2_close(fd);
        return EXIT_FAILURE;
    }

    // 设置视频格式
    memset(&fmt, 0, sizeof(fmt));
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    fmt.fmt.pix.width = 640;
    fmt.fmt.pix.height = 480;
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV;
    fmt.fmt.pix.field = V4L2_FIELD_INTERLACED;

    if (v4l2_ioctl(fd, VIDIOC_S_FMT, &fmt) < 0) {
        perror("无法设置视频格式");
        v4l2_close(fd);
        return EXIT_FAILURE;
    }
    printf("成功设置视频格式: %dx%d, 格式: YUYV\n", 
           fmt.fmt.pix.width, fmt.fmt.pix.height);

    // 新增：请求缓冲区（关键步骤）
    memset(&req, 0, sizeof(req));
    req.count = 1;  // 请求1个缓冲区
    req.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    req.memory = V4L2_MEMORY_MMAP;  // 使用内存映射方式

    if (v4l2_ioctl(fd, VIDIOC_REQBUFS, &req) < 0) {
        perror("无法请求缓冲区");
        v4l2_close(fd);
        return EXIT_FAILURE;
    }
    printf("成功请求 %d 个缓冲区\n", req.count);

    // 查询缓冲区信息
    memset(&buf, 0, sizeof(buf));
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    buf.memory = V4L2_MEMORY_MMAP;
    buf.index = 0;  // 查询第0个缓冲区

    if (v4l2_ioctl(fd, VIDIOC_QUERYBUF, &buf) < 0) {
        perror("无法查询缓冲区");
        v4l2_close(fd);
        return EXIT_FAILURE;
    }

    // 映射缓冲区
    buffer = v4l2_mmap(NULL, buf.length, PROT_READ | PROT_WRITE, MAP_SHARED, fd, buf.m.offset);
    if (buffer == MAP_FAILED) {
        perror("无法映射缓冲区");
        v4l2_close(fd);
        return EXIT_FAILURE;
    }
    printf("成功映射缓冲区，大小: %d bytes\n", buf.length);

    // 将缓冲区放入队列
    if (v4l2_ioctl(fd, VIDIOC_QBUF, &buf) < 0) {
        perror("无法将缓冲区放入队列");
        v4l2_munmap(buffer, buf.length);
        v4l2_close(fd);
        return EXIT_FAILURE;
    }

    // 开始捕获
    enum v4l2_buf_type type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (v4l2_ioctl(fd, VIDIOC_STREAMON, &type) < 0) {
        perror("无法开始捕获");
        v4l2_munmap(buffer, buf.length);
        v4l2_close(fd);
        return EXIT_FAILURE;
    }
    printf("开始视频捕获...\n");

    // 等待帧就绪
    fd_set fds;
    struct timeval tv;
    int r;

    FD_ZERO(&fds);
    FD_SET(fd, &fds);
    tv.tv_sec = 2;
    tv.tv_usec = 0;

    r = select(fd + 1, &fds, NULL, NULL, &tv);
    if (r == -1) {
        perror("select失败");
        v4l2_ioctl(fd, VIDIOC_STREAMOFF, &type);
        v4l2_munmap(buffer, buf.length);
        v4l2_close(fd);
        return EXIT_FAILURE;
    }
    if (r == 0) {
        fprintf(stderr, "捕获超时\n");
        v4l2_ioctl(fd, VIDIOC_STREAMOFF, &type);
        v4l2_munmap(buffer, buf.length);
        v4l2_close(fd);
        return EXIT_FAILURE;
    }

    // 从队列中取出缓冲区
    if (v4l2_ioctl(fd, VIDIOC_DQBUF, &buf) < 0) {
        perror("无法从队列中取出缓冲区");
        v4l2_ioctl(fd, VIDIOC_STREAMOFF, &type);
        v4l2_munmap(buffer, buf.length);
        v4l2_close(fd);
        return EXIT_FAILURE;
    }

    printf("成功捕获一帧图像，大小: %d bytes\n", buf.bytesused);

    // 停止捕获
    if (v4l2_ioctl(fd, VIDIOC_STREAMOFF, &type) < 0) {
        perror("无法停止捕获");
        v4l2_munmap(buffer, buf.length);
        v4l2_close(fd);
        return EXIT_FAILURE;
    }

    // 清理资源
    v4l2_munmap(buffer, buf.length);
    v4l2_close(fd);

    printf("所有测试操作完成，libv4l2工作正常!\n");
    return EXIT_SUCCESS;
}

~~~

* 在服务器的命令行执行下面的命令，编译该代码
* 注意：这里的决定路径请根据自己服务器的实际情况进行填写

~~~bash
${TOOLCHAIN_BIN}/${CROSS_PREFIX}-gcc -o test_libv4l2 test_libv4l2.c \
--sysroot="${SYSROOT}" \
-I/home/openharmony/pegasus/vendor/opensource/v4l-utils/install/include \
-I/home/openharmony/pegasus/vendor/opensource/v4l-utils/lib/include \
-L/home/openharmony/pegasus/vendor/opensource/v4l-utils/install/lib \
-lv4l2
~~~

![image-20251017170636644](pic/image-20251017170636644.png)

~~~bash
#1.将可执行文件test_libv4l2下载并挂载上板端
cd mnt
#2.添加v4l2的相关环境变量，参考5.3配置环境变量
chmod +x test_libv4l2
#3.运行测试
./test_libv4l2
~~~

![image-20251017170534770](pic/image-20251017170534770.png)



