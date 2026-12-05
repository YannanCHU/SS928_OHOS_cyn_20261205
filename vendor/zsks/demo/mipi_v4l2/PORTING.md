# MIPI-V4L2（移植到 vendor/zsks/demo）

原工程：`/Volumes/gutai/MIPI-V4L2`（Community-SDK 顶层，独立 Makefile）
移植目标：`vendor/zsks/demo/mipi_v4l2`，只保留 GCC 版本
移植日期：2026-11-17

链路不变：

```
sensor ─MIPI─▶ MIPI RX ─▶ VI(ISP) ─▶ VI 扩展通道 chn4（管线内缩放 → 1920x1080，YVU）
  ─▶ 写侧：色度换序 V→U + write() ─▶ /dev/video3（v4l2loopback，标准 NV12）
  ─▶ OpenCV 读回（CONVERT_RGB=0 + 手动 NV12→BGR）─▶ do_process() ─▶ NV12
  ─▶ ss_mpi_vo_send_frame ─▶ VO ─▶ HDMI 1080p
```

## 1. 目录内容

| 文件 | 说明 |
|---|---|
| `vi2vo_cv.cpp` | 主程序，原样移植（未改一行代码） |
| `Makefile` | **新写**，适配 demo 目录的构建约定 |
| `deploy/test_camera.sh` | 板端测试脚本，原样移植（板端路径 `/root/mipi-v4l2/` 未变） |
| `deploy/v4l2loopback.ko` | **已编好的内核模块**（vermagic 与板端一致） |
| `deploy/vi2vo_cv` | 主程序，`make` 时自动放入 |
| `v4l2loopback/` | 内核模块源码（0.15.4），`make ko` 的产物也落在这里 |
| `MIPI_V4L2_SUMMARY.md` | 原工程的完整使用手册，直接保留 |
| `PORTING.md` | 本文档：移植记录 + 问题清单 |
| `KO_BUILD.md` | **v4l2loopback.ko 编译指南**（完整步骤与踩坑说明） |

> `deploy/` 是**交付目录并入库**：里面放测试脚本、预编译 ko 和主程序，
> 整个目录拷到板端即可运行（不需要 `bin/`、`ko/` 子目录）。
> 中间产物 `build/`、`out/` 不入库，`make` 可随时重建。
> `deploy/v4l2loopback.ko` 是唯一必须保留的编译产物 —— 内核树已删，删了无法重编。

## 2. Makefile 的适配点

原工程在 SDK 顶层，自己拼 `PARAM_FILE`/`COMMON_DIR`；移植后改用 demo 统一入口：

```make
include ../Makefile.param            # CC/CXX/COMM_SRC/COMM_INC/MPI_LIBS/SDK_LIB/CFLAGS
include ../smp_linux_user_space.mak  # 最终链接规则（必须放最后）
```

踩到的三个坑（都已在 Makefile 里注释标明）：

| 坑 | 现象 | 处理 |
|---|---|---|
| `OPENSOURCE_PATH` 已被 SDK export | 指向 `platform/.../open_source`，OpenCV 路径拼错 | 改用 `ZSKS_OPENSOURCE` |
| `KERNEL_ROOT` 已被 SDK export | `?=` 静默失效，`make ko` 找错内核树 | 改用 `KO_KERNEL_ROOT` |
| `SENSOR0_TYPE` 默认 OS04A10 | SDK 原版无此枚举，编译报 `was not declared` | 打 zsks 补丁（见下） |

另外不再需要原工程的这些动作：`filter-out sample_comm_audio.c`（本 SDK 的 `COMM_SRC` 已按 `CONFIG_OT_AUDIO_SUPPORT` 条件拼装）、手工 `-Wl,-rpath`（demo 约定用 `-rpath-link`，板端库在系统路径）。

## 3. 前置条件：必须打 zsks 补丁

本案例用 **OS04A10**，而 SDK 原版只带 `hy_s0603`：

- `sample_sns_type` 枚举里没有 `OV_OS04A10_MIPI_4M_30FPS_12BIT`
- `mpp/out/lib` 只有 `libsns_hy_s0603.so`，缺 `libsns_os04a10.so`

zsks 自带的补丁负责补齐（`vendor/zsks/patch/gcc/0001-support-USB-Camera-and-mipi-camera.patch`，
共 18 个文件 + 6 个 sensor 库）。**本次已执行**：

```sh
cd vendor/zsks && ./patch_build.sh -gcc
```

备份在 `platform/.sdk_gcc_backup_before_zsks_patch/`（340 MB，含 sample 目录与 ot_sns_ctrl.h）。

> 换机器/重装 SDK 后必须先重跑这一步，否则编译报 `OV_OS04A10_... was not declared`。

## 4. 编译

```sh
export PATH=/home/ruanrenyong/toolchains/openeuler_gcc_arm64le/bin:$PATH
cd vendor/zsks/demo/mipi_v4l2

make          # -> out/vi2vo_cv，并自动拷一份到 deploy/vi2vo_cv
make deploy   # 同上 + 把 v4l2loopback/ 下新编的 ko 刷进 deploy/
```

实测产物：`ELF 64-bit LSB pie executable, ARM aarch64`，529 KB，依赖含
`libsns_os04a10.so` / `libopencv_*.so.411` 全套 MPP 库，符号 `SDK init ok` 存在
（`sdk_init.c` 已编入，user_space 模式必需，漏了会一启动就段错误）。

## 5. `make ko`：编译内核模块

`v4l2loopback.ko` 必须按 6.6.86 内核重编（板端原配是 4.19.90，vermagic 不匹配）。

**已编好的 ko 随工程提供**（`deploy/v4l2loopback.ko`，73 KB，
vermagic `6.6.86 SMP mod_unload aarch64`），正常情况下直接用即可，无需重编。

需要重编时，完整步骤见 **[KO_BUILD.md](KO_BUILD.md)**。三个关键点：

| 要点 | 说明 |
|---|---|
| 内核源码 | SDK 只带 patch。需从**清华镜像**下载 `linux-6.6.86.tar.gz`（kernel.org 本机超时） |
| defconfig | **必须传 `KERNEL_CFG=ss928v100_emmc_defconfig`**。SDK 的 `linux/Makefile` 里 `EMMC_FLAG` 未定义，传 `BOOT_MEDIA=emmc` 会静默使用 SPI 版 |
| Module.symvers | 编完内核需**单独** `make modules` 生成，否则 modpost 全报 undefined |

内核树已删除（1.8 GB，在 mipi_v4l2 之外）。缺失时 `make ko` 不报错中断，
而是打印完整指引。指到其他位置的内核树：

```sh
make ko KO_KERNEL_ROOT=/path/to/linux-6.6.y
```

> 变量名必须是 `KO_KERNEL_ROOT`，不能叫 `KERNEL_ROOT` —— SDK 已 export 同名变量。

## 6. 部署与运行（板端）

`deploy/` 已是可直接交付的目录，一条 `scp -r` 拷完即可：

```sh
# 停掉板端正在跑的进程，再覆盖（否则覆盖二进制会静默失败）
ssh root@<板> 'pkill -x vi2vo_cv'

scp -r deploy/* root@<板>:/root/mipi-v4l2/
# 展开后板端结构：
#   /root/mipi-v4l2/vi2vo_cv
#   /root/mipi-v4l2/test_camera.sh
#   /root/mipi-v4l2/v4l2loopback.ko

# 板端
cd /root/mipi-v4l2
chmod +x vi2vo_cv test_camera.sh
insmod v4l2loopback.ko devices=1 video_nr=3
./test_camera.sh --opencv          # 300 帧测试，测完自动还原常驻
./test_camera.sh --opencv --live   # 前台一直跑，Ctrl-C 停
```

> **板端脚本的默认路径是 `bin/` + `ko/` 子目录**，与本工程的扁平 `deploy/` 不同。
> 脚本支持环境变量覆盖，扁平部署时这样跑：
>
> ```sh
> BIN_DIR=/root/mipi-v4l2 KO=/root/mipi-v4l2/v4l2loopback.ko ./test_camera.sh --opencv
> ```
>
> 或者按脚本默认约定把文件摆成子目录：
> `mkdir -p bin ko && mv vi2vo_cv bin/ && mv v4l2loopback.ko ko/`。

> **先停进程再 scp**：覆盖正在运行的二进制会静默失败（"重启后行为没变"多半是这个原因）。

## 7. 与原始环境的差异（需要注意）

| 项 | 原工程 | 本移植 |
|---|---|---|
| 芯片/平台 | SS928V100（社区版 pegasus，Ubuntu 24.04） | 同 SDK 家族；本仓 `vendor/zsks` 面向 **Hi3403V100**（`build_config.json` 全标 Hi3403V100），编译用 `ss928v100_gcc` 平台目录 |
| OpenCV | 板端系统 4.6（因 4.11 读 V4L2 首帧必崩） | **vendor 自带 4.11**。若实测崩溃：加 `-y` 绕开 I420 路径，或改指向板端 4.6 |
| sensor | OS04A10 | 同（需补丁，已打） |
| 内核 | 6.6.86 | 同，但源码需自行下载（见 §5） |

`vi2vo_cv.cpp` 未做任何修改，所以 `MIPI_V4L2_SUMMARY.md` 里的所有实测数据、
踩坑速查（§6）依然适用，尤其是：

- `write()` 慢 70 倍 → 必须 `ss_mpi_sys_mmap_cached()` + 读前 `flush_cache`
- 读侧 `STREAMON` 报 EIO → 必须等写侧先写出 ≥1 帧
- 预览黑屏/灰屏 → 检查 VO 送帧尺寸是否等于窗口尺寸（1920x1080）
- 屏幕红蓝互换 → VO 帧标签必须是 `YUV_SEMIPLANAR_420`

## 8. 在 demo 顶层构建体系中的状态

`demo/Makefile` 用 `ls -d */` 自动发现子目录，所以 `mipi_v4l2` 会被自动纳入
`make all`。但 `vendor/zsks/build_config.json` 里没有登记本案例，若走
`vendor/build_sample.py` 的门禁流程，需要按现有条目格式补一条：

```json
{
  "buildTarget": "Pegasus-app",
  "relativePath": "demo/mipi_v4l2",
  "chip": "Hi3403V100",
  "buildDef": "GCC",
  "needSmoke": "false",
  "description": "MIPI摄像头V4L2节点与OpenCV回显"
}
```

当前**未添加**（改了会影响门禁脚本行为），需要时再补。

---

## 9. 待解决问题清单（2026-11-17 复核）

### P0-1 板端 OpenCV 版本不匹配（阻断运行）

| 项 | 值 |
|---|---|
| 编译期链接 | `libopencv_core.so.411` 等（vendor `opensource/opencv/gcc`，4.11） |
| 板端 zsks 文档给出的库 | `libopencv_world.so.413`（4.13，见 `vendor/zsks/demo/opencv_dnn/README.md` §7） |
| 后果 | 板端若只有 4.13，程序启动即报 `libopencv_core.so.411: cannot open shared object file` |

**对策（三选一）**：
1. 把 `vendor/opensource/opencv/gcc/lib/libopencv_{core,imgproc,imgcodecs,videoio}.so*`
   一并拷到板端（约几十 MB），配 `LD_LIBRARY_PATH`。与官方 `opencv_dnn` demo 做法一致。
2. 板端换成 4.11 库（若镜像内本来就是 4.11，则无此问题——**需上板 `ldconfig -p | grep opencv` 确认**）。
3. 改用 4.13 头文件+库重编（zsks 文档有完整交叉编译步骤）。

> 首次上板务必先跑 `ldconfig -p | grep opencv` 确认实际版本，再决定走哪条。

### P0-2 glibc 下限 2.38

交叉工具链 sysroot 是 glibc 2.38，二进制要求最高 `GLIBC_2.38`。
板端 Ubuntu 若低于 2.38（Ubuntu 22.04 是 2.35，24.04 是 2.39），会报
`version GLIBC_2.38 not found`。

zsks 提供 Ubuntu 24.04 镜像，**24.04 满足**；若你是 22.04 基线需换工具链或换镜像。
上板用 `ldd --version` 确认。

### ~~P1-1 v4l2loopback.ko 未编译~~ → 已解决

ko 已编译并随工程提供（`deploy/v4l2loopback.ko`），板端 insmod 验证通过。
重编方法见 [KO_BUILD.md](KO_BUILD.md)。

### P1-2 build_config.json 未登记

`vendor/zsks/build_config.json` 无本案例条目，走 `vendor/build_sample.py`
门禁流程时不会构建本 demo。格式见 §8。

### P1-3 共享 SDK 已被 zsks 补丁修改（不可逆风险）

`platform/ss928v100_gcc` 是 **git 子模块**，本补丁改动了其中 **21 个受版本控制的文件**：

```
M open_source/linux/Makefile
M osdrv/Makefile
M smp/a55_linux/mpp/out/include/ot_sns_ctrl.h
M smp/a55_linux/mpp/sample/Makefile.param
M smp/a55_linux/mpp/sample/common/{Makefile,sample_comm.h,sample_comm_isp.c,sample_comm_vdec.c,sample_comm_vi.c}
M smp/a55_linux/mpp/sample/{gfbg,hnr,snap,tde,vio,vo}/...
M smp/a55_linux/mpp/sample/smp_linux.mak
M smp/a55_linux/mpp/sample/svp/...
+ 6 个 sensor 库（libsns_os04a10 / os08a20 / sc450ai / sc450ai_2l / imx347_slave .so 与 .a）
```

外层仓库 `git status` 会显示 `M platform/ss928v100_gcc`（子模块指针变动）。

**影响**：其他 demo（`hnr_auto`、`opencv_ive` 等）现在也走打了补丁的 SDK。
理论上都是增强（新增 sensor 支持），但若出现异常编译/行为，需知道根因在这里。

**回滚**：
```sh
# 备份（本次已生成，340 MB）
platform/.sdk_gcc_backup_before_zsks_patch/sample_and_lib_20261117_142525.tar.gz

# 或用 git（会丢弃全部 patch 改动，含 sensor 库以外的修改）
cd platform/ss928v100_gcc && git checkout -- . && git clean -fd smp/a55_linux/mpp/out/lib
```

### P2-1 vendor/zsks 的芯片标注与实际编译平台不一致

`build_config.json` 里所有 demo 都标 `"chip": "Hi3403V100"`，
而实际编译走 `platform/ss928v100_gcc`（`cfg.mak` 中 `CONFIG_OT_ARCH=ss928v100`）。
本案例沿用同一套平台目录，行为与既有 demo 一致，无需处理，仅作记录。

### P2-2 OpenCV 4.11 读 V4L2 首帧的已知崩溃

原工程实测该版本"读 /dev/video3 第一帧必崩"（采集路径申请 MMZ 失败后空指针）。
本移植用的是同一大版本，**该风险仍在**。若上板崩溃：
- 先试 `./vi2vo_cv -y`（绕开 I420 路径）
- 仍崩则换板端 OpenCV 或参考 §P0-1 方案 3 重编

### 已解决（备查）

- ~~缺 OS04A10 枚举 / sensor 库~~ → 已打 zsks 补丁
- ~~Makefile 变量名冲突~~ → 改用 `ZSKS_OPENSOURCE` / `KO_KERNEL_ROOT`
- ~~编译报 `OV_OS04A10_... was not declared`~~ → 补丁后解决

---

## 10. v4l2loopback.ko 编译完成（2026-11-17 15:00）

### 已完成

| 步骤 | 结果 |
|---|---|
| 下载内核源码 | 清华镜像 `linux-6.6.86.tar.gz`（216 MB，kernel.org 在本机超时） |
| 解压 + 打 patch | `linux-6.6.86.patch` + `0001-zsks-gcc-linux-6.6.y.patch` 全部干净应用 |
| 内核编译 | `make -j32 CHIP=ss928v100 BOOT_MEDIA=emmc OSDRV_CROSS=aarch64-openeuler-linux-gnu`，1 分 3 秒 |
| 生成 Module.symvers | `make modules`（必需，否则 modpost 全报 undefined） |
| ko 编译 | `make ko` 通过，73 KB |
| 上板实测 | `insmod` 成功，`/dev/video10` 生成，数据通路验证通过 |

### vermagic 三方一致（关键）

```
板端内核 : 6.6.86 SMP mod_unload aarch64
编译内核 : 6.6.86 SMP mod_unload aarch64
生成 ko  : 6.6.86 SMP mod_unload aarch64
```

配置对照（`ss928v100_emmc_defconfig`）：`CONFIG_MODVERSIONS` 未开、`CONFIG_MODULE_SIG` 未开、
`CONFIG_LOCALVERSION` 为空、`CONFIG_SMP=y`。板端 `/proc/version` 显示编译工具链也是
`aarch64-openeuler-linux-gnu-gcc 12.3.1`，与本机 toolchains 完全一致 —— 这是 vermagic 能对上的前提。

### 本次修复的三个 Makefile 错误

1. `KO_KERNEL_ROOT` 层级算错：demo 在 `vendor/zsks/demo/mipi_v4l2`，
   到 `pegasus` 需 **4 层** `../`，原写 3 层。
2. `KO_SYMVERS` 指向 `vmlinux.symvers`（不存在），应为 `Module.symvers`。
3. `KBUILD_EXTRA_SYMBOLS=$(KO_SYMVERS)` 多余 —— 内核树默认已包含它，再传会报
   `exported twice`（ip_tunnel 等符号重复导出）。已移除。

### 板端实测命令

```sh
cd /root/mipi-v4l2
# 单个设备，双向能力（读写同节点）
insmod ko/v4l2loopback.ko devices=1 video_nr=10 card_label="Loop" exclusive_caps=0

# 推流端
ffmpeg -re -f lavfi -i "testsrc=s=640x480" -pix_fmt yuv420p -f v4l2 /dev/video10 -y
# 拉流端（并发）
ffmpeg -f v4l2 -i /dev/video10 -frames:v 1 -f rawvideo -pix_fmt yuv420p out.yuv -y
```

实测读回 `460800` 字节 = 640×480×1.5，与 YUV420 期望值精确一致。

### exclusive_caps 说明（易踩坑）

- `exclusive_caps=1`：设备只报 OUTPUT **或** CAPTURE，不能同时。
  写入端能开、读取端会报 `Not a video capture device`。适合「一个进程写、另一个进程读」的桥接场景。
- `exclusive_caps=0`：同时具备 Capture + Output + Read/Write。
  但**必须有生产者在推流**，否则 capture 端 `VIDIOC_STREAMON` 返回 EIO。
  这不是模块问题，是无数据源时的正常行为。

### 板端现状

- `/dev/video*` 原本一个都没有（MPP 走私有 IOCTL，不暴露 V4L2）。
- 现在 loopback 提供了 `/dev/video10`、`/dev/video11`。
- **注意：loopback 只提供「假摄像头」作为输出端，它不能采集真实 sensor。**
  真实 sensor（`hy_s0603`）走 MPP 私有接口，需要用 MPP 采集后写入 loopback，
  或直接改程序走 MPP API。

---

## 11. 自包含构建改造（2026-11-17 15:15）

### 为什么改

原 Makefile 直接 include `../smp_linux_user_space.mak`，它的默认规则是：

```make
COMM_OBJ := $(COMM_SRC:%.c=%.o)      # COMM_SRC 指向 SDK 的 sample/common/*.c
$(COMM_OBJ): %.o : %.c
	$(CC) ... -c $< -o $@             # .o 生成在源文件旁边 → 写进 SDK 目录
```

结果是**每次编译都会往 `platform/.../mpp/sample/common/` 里丢 14 个 `.o`**，
污染共享 SDK。这正是本次改造要解决的核心问题。

### 改成了什么

不再用 `smp_linux_user_space.mak` 的规则，改为：

| 项 | 做法 |
|---|---|
| 变量来源 | 仍 `include ../Makefile.param`（取 CC/CXX/REL_LIB/MPI_LIBS/SDK_LIB/CFLAGS/COMM_SRC） |
| 中间文件 | 全部输出到 `$(PWD)/build/`，用 `VPATH := $(PWD):$(COMMON_DIR)` 定位源文件 |
| 编译规则 | 自己写 `build/%.o: %.cpp` 与 `build/%.o: %.c` |
| 链接 | 自己写完整链接行，产物仍在 `out/vi2vo_cv`（目标名不变） |
| `make clean` | 只删 `build/` 与 `out/`，不碰 SDK |

### 验证结果

```
SDK common 下 .o 数量        : 0     ✅
SDK 受控文件改动数            : 21    ✅（= zsks 补丁，无新增）
子模块未跟踪文件              : 仅补丁自带的 sensor 库 + patch ✅
本目录 build/ 中间文件        : 15 个 ✅
产物                          : out/vi2vo_cv 468KB, ARM aarch64 ✅
```

### 顺带修正的两个隐藏 bug

1. **`SENSOR_LIBS` / `INIPARSER_LIB` 是空变量** —— 全 SDK 里搜不到定义。
   原 Makefile 在链接行引用它们，实际展开为空。sensor 库其实早就由
   `MPI_LIBS += -lsns_hy_s0603 ... -lsns_os04a10 ...` 带上了。
   已从链接行移除，避免误导。
2. **`CFLAGS` 缺 `$(COMM_INC)`** —— 原由 `smp_linux_user_space.mak` 补上，
   自己写规则后必须显式加，否则 `#include "sample_comm.h"` 找不到。

### make ko 的现状

内核源码树已删除（1.8G，且它在 mipi_v4l2 之外）。现在 `make ko` 会打印
完整指引而不是报错中断。**已编好的 ko 在 `deploy/v4l2loopback.ko`**：

```
vermagic: 6.6.86 SMP mod_unload aarch64   （与板端内核完全一致）
大小    : 73 KB
状态    : 已在开发板 insmod 验证通过
```

重编时 `make ko` 的产物落在 `v4l2loopback/v4l2loopback.ko`，随后自动刷进 `deploy/`。
`make deploy` 也会优先用 `v4l2loopback/` 下新编的，没有再沿用 `deploy/` 里的预编译件。

### 工程目录结构

```
mipi_v4l2/
├── Makefile              自包含构建 + ko + deploy
├── vi2vo_cv.cpp          原样未改
├── MIPI_V4L2_SUMMARY.md  原使用手册
├── PORTING.md            本文档
├── KO_BUILD.md           ko 编译指南
├── build/                中间产物（15 个 .o，可 make clean）
├── out/vi2vo_cv          可执行文件
├── deploy/               交付目录（入库，整目录拷板子）
│   ├── vi2vo_cv              make 时自动放入
│   ├── test_camera.sh        板端脚本
│   └── v4l2loopback.ko       预编译内核模块
└── v4l2loopback/         源码 0.15.4
```

---

## 12. 目录清理与 ko 保留（2026-11-17 15:26）

工程目录已清理掉**中间编译产物**，但保留已编好的 `v4l2loopback.ko`。

### 已删除

| 项 | 大小 | 说明 |
|---|---|---|
| `build/` | 8.9 MB | 15 个 .o（含 vi2vo_cv.o 7.4 MB），`make` 可重建 |
| `out/vi2vo_cv` | 468 KB | 可执行文件，`make` 可重建 |
| `v4l2loopback/utils/v4l2loopback-ctl` | 51 KB | **x86-64** ELF，板端(aarch64)用不了，是本机 make 误产物 |
| `v4l2loopback/utils/v4l2loopback-ctl.o` | 50 KB | 同上 |

### 已保留

| 项 | 大小 | 原因 |
|---|---|---|
| `deploy/v4l2loopback.ko` | 73 KB | **保留**。内核源码树已删除，删了无法重编 |
| `deploy/test_camera.sh` | 5.9 KB | 板端运行脚本 |
| `deploy/vi2vo_cv` | 468 KB | 主程序，`make` 自动刷新 |

### 现在的目录结构

```
mipi_v4l2/                    1.1 MB（含 deploy）
├── Makefile                  自包含构建（all / deploy_main / ko / ko_clean / deploy / clean / help）
├── vi2vo_cv.cpp              源码，原样未改
├── MIPI_V4L2_SUMMARY.md      原使用手册
├── PORTING.md                本文档（移植记录 + 问题清单）
├── KO_BUILD.md               v4l2loopback.ko 编译指南（完整步骤）
├── deploy/                   交付目录（入库）
│   ├── vi2vo_cv              make 自动放入
│   ├── test_camera.sh        板端运行脚本
│   └── v4l2loopback.ko       已编好，vermagic 6.6.86 与板端一致
└── v4l2loopback/
    └── （0.15.4 源码，无 .o/.cmd/.mod）
```

### 重建方法

```sh
export PATH=/home/ruanrenyong/toolchains/openeuler_gcc_arm64le/bin:$PATH
make            # 产出 out/vi2vo_cv，并拷一份到 deploy/
make deploy     # 同上 + 把新编的 ko 刷进 deploy/
make clean      # 清 build/ 与 out/（不删 deploy 里的 ko 和脚本）
make ko_clean   # 才清 ko 的中间产物
```

已验证：`make` 从零编译成功（`mipi_v4l2 build success`），
`deploy/vi2vo_cv` 与 `out/vi2vo_cv` md5 一致，`make clean` 后 ko 仍在。

### 需要重编 ko 时

见 **KO_BUILD.md**。要点：

1. 内核源码树已删除（1.8 GB，在 mipi_v4l2 之外），需重新下载
2. 必须用清华镜像（kernel.org 在本机超时）
3. **必须传 `KERNEL_CFG=ss928v100_emmc_defconfig`** —— SDK 的 `linux/Makefile` 里
   `EMMC_FLAG` 未定义，传 `BOOT_MEDIA=emmc` 会静默使用 SPI 版配置
4. 必须单独 `make modules` 生成 `Module.symvers`，否则 modpost 全报 undefined

### 当前 ko 状态

```
大小     : 74448 bytes (73 KB)
md5      : 2287cb20968ae90d1de9805c60c7251d
架构     : ELF 64-bit LSB relocatable, ARM aarch64
vermagic : 6.6.86 SMP mod_unload aarch64
板端验证 : insmod 成功，/dev/video10 生成，数据通路读写验证通过
```
