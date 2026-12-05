# 编译 v4l2loopback.ko

本目录 `deploy/v4l2loopback.ko` **已编译好并随工程提供**，正常情况下不需要重新编译。
本文说明在什么情况下需要重编、以及完整的编译步骤。

---

## 0. 先确认是否真的需要重编

```sh
cd /home/ruanrenyong/hisi/HiSpark/pegasus/vendor/zsks/demo/mipi_v4l2
ls -lh deploy/v4l2loopback.ko
export PATH=/home/ruanrenyong/toolchains/openeuler_gcc_arm64le/bin:$PATH
aarch64-openeuler-linux-gnu-strings deploy/v4l2loopback.ko | grep vermagic
```

期望输出：

```
vermagic=6.6.86 SMP mod_unload aarch64
```

只要这行与板端 `uname -r` 的前缀（`6.6.86`）一致，**就可以直接用，无需重编**。

需要重编的唯二情况：

| 情况 | 说明 |
|---|---|
| 板端内核版本变了 | vermagic 不匹配，`insmod` 会报 `Invalid module format` |
| 改了 `v4l2loopback.c` | 例如改默认参数、加调试打印 |

---

## 1. 为什么必须交叉编译

`.ko` 是内核模块，编译时必须有**内核构建树**提供 `Kbuild`、头文件、`Module.symvers`。
而开发板上：

- 没有 `/lib/modules/`（不存在内核模块目录）
- 没有 gcc / make
- 内存只有约 400 MB

所以只能在 x86 编译服务器上交叉编译，再把 `.ko` 拷到板端。

SDK 里的 `platform/ss928v100_gcc/open_source/linux/` 目录**只有 patch，没有内核源码**，
源码需要自行下载。

---

## 2. 前置条件

```sh
# 工具链必须与板端内核一致（板端 /proc/version 显示的就是这一套）
export PATH=/home/ruanrenyong/toolchains/openeuler_gcc_arm64le/bin:$PATH
aarch64-openeuler-linux-gnu-gcc --version   # 期望 12.3.1
```

> **为什么必须用 openeuler 这套？**
> 板端内核的编译工具链就是 `aarch64-openeuler-linux-gnu-gcc 12.3.1`。
> 用 SDK 默认的 `aarch64-v01c01-linux-gnu` 编出来的 `.ko`，vermagic 里的
> 编译器相关字段可能对不上，加载时会报 `version magic ... should be ...`。

检查磁盘空间（需要约 2 GB）：

```sh
df -h /home
```

---

## 3. 下载内核源码

kernel.org 在本服务器上超时，**必须用国内镜像**：

```sh
cd /home/ruanrenyong/hisi/HiSpark/pegasus/platform/ss928v100_gcc/open_source/linux

curl -fLO https://mirrors.tuna.tsinghua.edu.cn/kernel/v6.x/linux-6.6.86.tar.gz

# 校验完整性（约 216 MB）
ls -lh linux-6.6.86.tar.gz
gzip -t linux-6.6.86.tar.gz && echo "包完整"
```

备选镜像（清华不通时依次尝试）：

```
https://mirrors.aliyun.com/linux-kernel/v6.x/linux-6.6.86.tar.gz
https://mirrors.ustc.edu.cn/kernel/v6.x/linux-6.6.86.tar.gz
```

> **tar 包不要解压**。下一步的 `make` 会自动解压、改名并打补丁。

---

## 4. 编译内核构建树

`linux/Makefile` 会自动完成：解压 → `mv linux-6.6.86 linux-6.6.y` →
打 `linux-6.6.86.patch`（海思主补丁）→ 打 `0001-zsks-gcc-linux-6.6.y.patch`（zsks 补丁）→ 编译。

```sh
cd /home/ruanrenyong/hisi/HiSpark/pegasus/platform/ss928v100_gcc/open_source/linux
export PATH=/home/ruanrenyong/toolchains/openeuler_gcc_arm64le/bin:$PATH

make -j32 \
     KERNEL_CFG=ss928v100_emmc_defconfig \
     CHIP=ss928v100 \
     OSDRV_CROSS=aarch64-openeuler-linux-gnu
```

384 核机器上约 **1 分钟**完成。

### ⚠ 关于 defconfig 的坑（重要）

`linux/Makefile` 里写的是：

```make
KERNEL_CFG ?=$(CHIP)_$(EMMC_FLAG)defconfig
```

但 **`EMMC_FLAG` 这个变量从未定义**（文件里只定义了 `MEDIUM_FLAG`，且没被使用）。
所以：

| 你传的参数 | 实际使用的 defconfig | 结果 |
|---|---|---|
| （不传） | `ss928v100_defconfig` | SPI 版，182 行精简骨架 |
| `BOOT_MEDIA=emmc` | `ss928v100_defconfig` | **静默无效**，仍是 SPI 版 |
| `EMMC_FLAG=_emmc_` | `ss928v100__emmc_defconfig` | 双下划线，文件不存在，报错 |
| `KERNEL_CFG=ss928v100_emmc_defconfig` | `ss928v100_emmc_defconfig` | ✅ 正确 |

**结论：必须直接传 `KERNEL_CFG`**，不要用 `BOOT_MEDIA` 或 `EMMC_FLAG`。

两个 defconfig 在 ko 兼容项上是一致的（`CONFIG_SMP=y`、`CONFIG_MODVERSIONS` 未开、
`CONFIG_LOCALVERSION=""`），所以 vermagic 都能对上；但 eMMC 版是全量配置（1038 项），
与板端实际启动介质匹配，推荐用这个。

---

## 5. 生成 Module.symvers（容易漏）

第 4 步只编了 `vmlinux`、`uImage` 和 `scripts/module.lds`，**不会生成 `Module.symvers`**。
缺这个文件时编 `.ko` 会在 modpost 阶段报一堆 `undefined!` 符号错误。

```sh
cd /home/ruanrenyong/hisi/HiSpark/pegasus/platform/ss928v100_gcc/open_source/linux/linux-6.6.y
export PATH=/home/ruanrenyong/toolchains/openeuler_gcc_arm64le/bin:$PATH

make -j32 ARCH=arm64 CROSS_COMPILE=aarch64-openeuler-linux-gnu- modules

# 确认已生成（约 495 KB）
ls -lh Module.symvers
```

---

## 6. 编译 ko

```sh
cd /home/ruanrenyong/hisi/HiSpark/pegasus/vendor/zsks/demo/mipi_v4l2
export PATH=/home/ruanrenyong/toolchains/openeuler_gcc_arm64le/bin:$PATH

make ko
```

产物：`v4l2loopback/v4l2loopback.ko`（约 73 KB）
，Makefile 随后会自动 `cp` 一份到 `deploy/v4l2loopback.ko`（交付目录）。

如果内核树不在默认位置，用变量覆盖：

```sh
make ko KO_KERNEL_ROOT=/your/path/to/linux-6.6.y
```

> 变量名必须是 `KO_KERNEL_ROOT`，**不能叫 `KERNEL_ROOT`** ——
> SDK 的 `Makefile.linux.param` 已经 `export KERNEL_ROOT`，同名赋值会被静默忽略。

---

## 7. 验证产物

```sh
cd /home/ruanrenyong/hisi/HiSpark/pegasus/vendor/zsks/demo/mipi_v4l2
export PATH=/home/ruanrenyong/toolchains/openeuler_gcc_arm64le/bin:$PATH

# 架构必须是 ARM aarch64
file deploy/v4l2loopback.ko

# vermagic 必须与板端一致
aarch64-openeuler-linux-gnu-strings deploy/v4l2loopback.ko | grep vermagic

# 不应有未定义符号
aarch64-openeuler-linux-gnu-nm -u deploy/v4l2loopback.ko
```

期望：

```
ELF 64-bit LSB relocatable, ARM aarch64, ...
vermagic=6.6.86 SMP mod_unload aarch64
```

---

## 8. 部署到开发板并加载

`deploy/` 就是要拷到板端的目录，扁平结构（ko 与 main 同级）：

```sh
# 整目录上板（推荐）
scp -r deploy/* root@192.168.137.2:/root/mipi-v4l2/

# 或只更新 ko
scp deploy/v4l2loopback.ko root@192.168.137.2:/root/mipi-v4l2/

# 板端加载（exclusive_caps=0 支持读写双向）
ssh root@192.168.137.2
cd /root/mipi-v4l2
insmod v4l2loopback.ko devices=1 video_nr=10 card_label="Loop" exclusive_caps=0

lsmod | grep v4l2loopback
ls -la /dev/video10
dmesg | tail -5
```

> `test_camera.sh` 默认按 `bin/` + `ko/` 子目录找文件。若按上面扁平部署，
> 用 `BIN_DIR=/root/mipi-v4l2 KO=/root/mipi-v4l2/v4l2loopback.ko ./test_camera.sh --opencv`，
> 或先 `mkdir -p bin ko && mv vi2vo_cv bin/ && mv v4l2loopback.ko ko/`。

---

## 9. 清理

```sh
# 只清 v4l2loopback/ 里的 ko 中间产物（deploy/ 下的 ko 不受影响）
cd /home/ruanrenyong/hisi/HiSpark/pegasus/vendor/zsks/demo/mipi_v4l2
make ko_clean

# 彻底删除内核源码树（释放约 1.8 GB，但之后重编 ko 要重新走第 3 步）
cd /home/ruanrenyong/hisi/HiSpark/pegasus/platform/ss928v100_gcc/open_source/linux
make distclean
```

> 若内核树已删除，`make ko` 不会报错中断，而是打印完整指引（含上述步骤）。
> 已编好的 `deploy/v4l2loopback.ko` 不受影响，可继续使用。

---

## 10. 常见问题

### `Invalid module format` / `version magic ... should be`

vermagic 不匹配。检查三方是否一致：

```sh
# 板端
ssh root@192.168.137.2 'uname -r; cat /proc/version'
# 编译机 ko
aarch64-openeuler-linux-gnu-strings v4l2loopback.ko | grep vermagic
```

常见原因是内核版本号不同、或用了不同交叉工具链。

### `undefined symbol ...` / modpost 报错

漏了第 5 步，`Module.symvers` 不存在或不完整。

### `exported twice: ...`（如 `ip_tunnel`）

不要在 `make -C $(KO_KERNEL_ROOT)` 时额外传 `KBUILD_EXTRA_SYMBOLS`。
内核树默认已包含自己的 `Module.symvers`，重复传入会导致符号重复导出。
本工程的 `Makefile` 已处理，无需干预。

### `make[1]: *** .../linux-6.6.y: No such file or directory`

内核树没建好，或路径层级不对。本工程默认路径是：

```
$(PWD)/../../../../platform/ss928v100_gcc/open_source/linux/linux-6.6.y
```

`mipi_v4l2` → `demo` → `zsks` → `vendor` → `pegasus`，需要 **4 层** `../`。

### `insmod: ERROR: could not insert module: File exists`

模块已加载，先卸载：

```sh
rmmod v4l2loopback
```

### 加载成功但读取端报 `Not a video capture device`

`exclusive_caps=1` 时设备只声明 OUTPUT 或 CAPTURE 之一。
桥接场景（一个进程写、另一个进程读）用 `exclusive_caps=0`，但**必须有生产者在推流**，
否则 capture 端 `VIDIOC_STREAMON` 返回 `EIO`。这不是模块问题。

---

## 附：一条命令走完全流程

```sh
export PATH=/home/ruanrenyong/toolchains/openeuler_gcc_arm64le/bin:$PATH

# 1) 下载内核
cd /home/ruanrenyong/hisi/HiSpark/pegasus/platform/ss928v100_gcc/open_source/linux
curl -fLO https://mirrors.tuna.tsinghua.edu.cn/kernel/v6.x/linux-6.6.86.tar.gz

# 2) 建内核树
make -j32 KERNEL_CFG=ss928v100_emmc_defconfig CHIP=ss928v100 OSDRV_CROSS=aarch64-openeuler-linux-gnu

# 3) 生成 Module.symvers
cd linux-6.6.y
make -j32 ARCH=arm64 CROSS_COMPILE=aarch64-openeuler-linux-gnu- modules
cd ..

# 4) 编 ko
cd /home/ruanrenyong/hisi/HiSpark/pegasus/vendor/zsks/demo/mipi_v4l2
make ko

# 5) 验证（make ko 会同时刷一份到 deploy/）
aarch64-openeuler-linux-gnu-strings v4l2loopback/v4l2loopback.ko | grep vermagic
```
