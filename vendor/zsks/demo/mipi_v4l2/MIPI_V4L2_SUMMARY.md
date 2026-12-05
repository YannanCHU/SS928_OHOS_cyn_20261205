# MIPI-V4L2 使用手册（SS928V100 · OpenCV 链路）

> **平台**：SS928V100 / 易百纳 HiEuerPI_V1.2 ｜ **SDK**：社区版 pegasus（内核 6.6.86 + Ubuntu 24.04）
> **一句话**：把板载 MIPI 摄像头（OS04A10）做成标准 V4L2 节点（未压缩 NV12、消费者零解码），同一进程里用 OpenCV 读回、处理后送 HDMI 实时显示。
> **现状**：33.8 fps 满速（0 丢帧）｜ 节点 `NV12:1920x1080@30` ｜ 端到端约 0.2~0.3 s ｜ 颜色已逐字节验证
> **最后更新**：2026-09-24

> ⚠️ **本文是原工程（`/home/hisi2025_4/rry/Community-SDK/MIPI-V4L2`）的使用手册，原样保留。**
> 移植到 `vendor/zsks/demo/mipi_v4l2` 后，构建与部署路径以 **PORTING.md** 为准：
> 产物为 `deploy/{vi2vo_cv, test_camera.sh, v4l2loopback.ko}`（扁平结构，无 `bin/`、`ko/` 子目录），
> 一条 `scp -r deploy/* root@<板>:/root/mipi-v4l2/` 即可上板。

---

## 1. 链路与结论一览

```
sensor ─MIPI─▶ MIPI RX ─▶ VI(ISP) ─▶ VI 扩展通道 chn4（管线内缩放 2688x1520 → 1920x1080，YVU）
  ─▶ 写侧：色度换序 V→U + write() ─▶ /dev/video3（v4l2loopback 虚拟节点，标准 NV12）
  ─▶ OpenCV 读回（CONVERT_RGB=0 + 手动 NV12→BGR）─▶ do_process() 处理 ─▶ 转回 NV12
  ─▶ ss_mpi_vo_send_frame（帧标签 YUV_SEMIPLANAR_420）─▶ VO ─▶ HDMI 1080p60
```

| 关键结论 | 值 |
|---|---|
| 帧率 | **33.8 fps**（= sensor 上限；0 丢帧；写侧长稳 6 万帧 0 失败） |
| 节点 | `NV12:1920x1080@30`，一帧 3,110,400 B（stride=1920），未压缩 |
| 延迟 | 端到端约 **0.2~0.3 s**；基础链路（写侧→节点→上屏）分解 141.8 ms，大头是队列深度（§5.3） |
| 颜色 | 节点 = 标准 NV12（VI 实际 V 在前，写侧换序）；屏幕与消费者颜色已实测正确 |
| 独占 | 节点**每方向只能 1 个使用者**（写侧、读侧各一）；`vi2vo_cv` 自己占两侧 |

---

## 2. 快速上手

### 2.1 板端常驻（最常用）

```sh
# 重启后先加载 v4l2loopback（每次重启一次）
insmod /root/mipi-v4l2/ko/v4l2loopback.ko devices=1 video_nr=3

# 起常驻（后台）
nohup /root/mipi-v4l2/bin/vi2vo_cv -n 0 > /root/vi2vo_cv_live.log 2>&1 &

# 停止
pkill vi2vo_cv
```

### 2.2 一键测试脚本（推荐）

```sh
./test_camera.sh --opencv          # 300 帧测试，测完自动还原常驻
./test_camera.sh --opencv --live   # 前台一直跑（Ctrl-C 停）
./test_camera.sh --all             # 快速自检 + 300 帧 + 抓屏 PNG
./test_camera.sh -h                # 全部选项
```

脚本自动做：insmod → 清理旧进程（等它完整退出）→ timeout 兜底 → 测完还原常驻。

### 2.3 常用操作

| 想做的事 | 怎么做 |
|---|---|
| **换成自己的处理** | 只改 `vi2vo_cv.cpp` 的 `do_process()`（现在只叠左上角一行状态文字），重编部署 |
| 抓一张 HDMI 画面核对 | `vi2vo_cv -n 300 -s /tmp/screen.raw`（NV12 raw；转 PNG 见 §5.1 附注） |
| 重启板子后 | ① 配 eth0（下表）② insmod ③ 起常驻 |
| 板端网络 | Mac `en3` = 192.168.137.1 ↔ 板 `eth0` = 192.168.137.2（直连、无 DHCP、手工配：`ip addr add 192.168.137.2/24 dev eth0 && ip link set eth0 up`） |

---

## 3. 编译与部署

### 3.1 编译（编译服务器上）

```sh
export PATH=/home/hisi2025_4/hispark/openeuler_gcc_arm64le/bin:$PATH
cd /home/hisi2025_4/rry/Community-SDK/MIPI-V4L2

make          # 编 vi2vo_cv
make ko       # 编 v4l2loopback.ko
make deploy   # 全编 + 打包到 deploy/{bin,lib,ko}
```

产出：`vi2vo_cv`（约 1 MB，链接板端系统 OpenCV 4.6）、`v4l2loopback.ko`（74 KB）。

**Makefile 的 4 个必须点**：

| 点 | 说明 |
|---|---|
| 复用 SDK 的 `COMM_SRC` | 含 `sdk_init.c`/`sdk_exit.c` —— 覆盖会一启动就段错误（§6） |
| `filter-out sample_comm_audio.c` | 该音频源头文件按 sample 目录相对路径找，外部工程编不过 |
| `PARAM_FILE` 用相对路径 + 设置 `COMMON_DIR` | SDK 用 `pwd`+`dirname` 拼路径，绝对路径会拼错 |
| rpath 写 `-Wl,-rpath,'$$ORIGIN/../lib'` | 不加单引号会被 shell 展开成 `/../lib` |

### 3.2 部署（scp 到板子）

> 移植后 `deploy/` 是扁平结构，下列路径为**原工程形态**，移植版见 PORTING.md §6。

```sh
scp deploy/bin/vi2vo_cv root@192.168.137.2:/root/mipi-v4l2/bin/
scp deploy/ko/v4l2loopback.ko root@192.168.137.2:/root/mipi-v4l2/ko/
scp deploy/test_camera.sh root@192.168.137.2:/root/mipi-v4l2/
```

MPP 动态库不用带（镜像 `/usr/lib` 全套自带：`ldd … | grep -c 'not found'` → 0）。

> ⚠️ **必须先停进程再 scp**：覆盖正在运行的二进制会静默失败——"重启后行为没变"多半是这个原因。

### 3.3 `v4l2loopback.ko` 必须重编

板端原 ko 按 4.19.90 编，与 6.6.86 内核 `vermagic` 不匹配。且内核树只编过 `vmlinux`、顶层没有
`Module.symvers`，所以要显式指 `vmlinux.symvers`（`make ko` 已封装）：

```sh
make -C <SDK>/open_source/linux/linux-6.6.y M=$PWD/v4l2loopback ARCH=arm64 \
     CROSS_COMPILE=aarch64-openeuler-linux-gnu- \
     KBUILD_EXTRA_SYMBOLS=<SDK>/open_source/linux/linux-6.6.y/vmlinux.symvers modules
```

### 3.4 板端环境备忘

- 开机自动加载全部 `ot_*.ko`（`/ko/load_ss928v100_user`），**只需额外 insmod v4l2loopback**。
- Ubuntu 24.04 默认禁止 root 密码 ssh：改 `PermitRootLogin yes` + `echo 'root:root' | chpasswd` + 重启 ssh。
- 传感器：OS04A10 接 sensor0 / i2c-5；启动参数里的 `SNS_TYPE0=hy_s0603` 不影响它（实测正常初始化）。

---

## 4. 链路是怎么实现的

### 4.1 写侧（sensor → 节点）

1. **VI 扩展通道**输出 1920x1080（管线内缩放，不做逐帧 VGS）：

   ```c
   ext_attr.bind_chn = 0;                          /* 依附物理 chn0 */
   ext_attr.src_type = OT_EXT_CHN_SRC_TYPE_TAIL;
   ext_attr.size = {1920, 1080};                   /* 管线内缩放 */
   ext_attr.pixel_format = OT_PIXEL_FORMAT_YVU_SEMIPLANAR_420;
   ext_attr.depth = 2;                             /* >0 才能用户态取帧 */
   ss_mpi_vi_set_ext_chn_attr(pipe, 4, &ext_attr);
   ss_mpi_vi_enable_chn(pipe, 4);
   ```

2. **用户态取帧**：`ss_mpi_vi_get_chn_frame()` → 帧在 MMZ → 用 **cached 映射**读（否则慢 70 倍，§6）：

   ```c
   vir = ss_mpi_sys_mmap_cached(phys, size);
   ss_mpi_sys_flush_cache(phys, vir, size);        /* 帧是硬件写的，读前必须刷 */
   ```

3. **色度换序**：VI 输出的 `YVU_SEMIPLANAR_420` 实际 **V 在前**；就地交换字节对（~1.9 ms/帧）
   → 节点内容 = **标准 NV12**（U 在前）。换序是对 cached 映射的写，之后要再 `flush_cache` 一次。

4. `write(fd, vir, 3.11MB)` 写进 `/dev/video3`。

### 4.2 读侧（节点 → HDMI）

- **节点**：v4l2loopback 虚拟设备，fourcc = NV12。
- **OpenCV 读回**：`cv::VideoCapture(dev, CAP_V4L2)` + **`CONVERT_RGB=0`** 拿原始 NV12
  → 手动 `cvtColor(raw, bgr, COLOR_YUV2BGR_NV12)`。**不要用默认的内部转换**（其 U/V 处理与手动不一致）。
- **回送上屏**：处理后的 BGR →（`BGR2YUV_I420` + 交织）标准 NV12 → 写进 VO 的 VB 块 →
  `ss_mpi_vo_send_frame`。帧的 `pixel_format` **必须是 `OT_PIXEL_FORMAT_YUV_SEMIPLANAR_420`**
  （标成 YVU 会屏显红蓝互换）。
- **VO**：layer0/chn0 用户通道（不绑 VPSS），窗口 1920x1080 —— **送帧尺寸必须与它一致**。

### 4.3 三个设计决策（为什么是这样）

| 决策 | 原因 |
|---|---|
| 直接走 VI 用户态取帧，不用 VPSS | `ss_mpi_vpss_get_chn_frame()` 在本 SDK/板上必段错误（老 SDK 4 种拓扑 + 社区版复测全不可用）；VI 用户态取帧稳定 |
| 用 v4l2loopback 虚拟节点 | 海思没有 V4L2 内核驱动（走私有框架）；真硬件节点需海思开源约 7 个内核模块（见附录） |
| 节点里放 NV12 | ffmpeg / OpenCV / v4l2-ctl 都原生支持（ffmpeg 的 v4l2 输入表只有 NV12、没有 NV21）；消费者 mmap 直拿、零解码 |

---

## 5. 实测数据

### 5.1 验证结果（社区版 6.6.86 / Ubuntu 24.04）

| 环节 | 结果 |
|---|---|
| OS04A10 初始化 | ✅ `os04a10 24Mclk 4M30fps(MIPI) 12bit linear init success!` |
| VI 用户态取帧 | ✅ 扩展通道 depth=2，60 帧 0 失败（33.9 fps） |
| 写 `/dev/video3` | ✅ 300/300 帧成功；长稳 60,600 帧 0 次写失败 |
| 节点内容 | ✅ `NV12:1920x1080@30`，3,110,400 B/帧，0 丢帧 |
| 读回 + 显示 | ✅ 298/298 帧送帧 0 失败；HDMI 1920x1080@60 |
| 帧率 | ✅ **33.8 fps**（帧间隔 p50 29.59 ms；与 sensor 像素时钟有关，非本工程引入） |
| 画面 | ✅ 抓屏可还原真实摄像头画面；颜色与实景一致（判据：均匀照明下"白顶灯 + 暖肤色"必须同时成立） |

> 抓屏转 PNG：`python3 -c "import cv2,numpy as np; d=np.fromfile('/tmp/screen.raw',np.uint8).reshape(1620,1920); cv2.imwrite('/tmp/screen.png', cv2.cvtColor(d, cv2.COLOR_YUV2BGR_NV12))"`

### 5.2 写侧分段计时

| 阶段 | 用时 | 说明 |
|---|---|---|
| 取帧（含等 sensor + 管线内缩放） | 26.0 ms | 与 sensor 同速，时间花在等 |
| `mmap_cached` + flush + 换序 | 2.12 ms | 换序占 ~1.9 ms |
| `write()` | 1.11 ms | 3.11 MB/帧 → ~2.8 GB/s |
| **帧间隔** | **29.6 ms（33.8 fps）** | 0 丢帧 |

> 优化前后：`write()` **76.1 ms → 约 1.1 ms**（帧率 12 → 33.8 fps），根因见 §6。

### 5.3 端到端时延分解（基础链路）

| 段 | 平均 | 折合帧数 |
|---|---|---|
| VI/ISP 管线年龄（取到时已等） | 48.5 ms | 1.6 |
| 写侧用户态（mmap+flush+换序+write） | 3.2 ms | 0.1 |
| **节点跳**（write 完成 → 可被读到） | **59.3 ms** | 2.0 |
| 消费侧（memcpy + 送 VO） | 1.1 ms | ~0 |
| 显示队列（送 VO → 上屏） | 29.6 ms | 1.0 |
| **合计** | **141.8 ms** | **4.8** |

**结论**：时延由**队列深度**决定、不是计算——自己代码只占 4.3 ms（3%）。
`vi2vo_cv` 整链因 OpenCV 侧缓冲约 0.2~0.3 s。

**压不动（都试过，别再试）**：VI depth 2→1 无变化｜VO 缓冲 3→2/1 被拒｜loopback `max_buffers=8` 更差（写失败 216 次）。

### 5.4 外部工具读节点（实测）

| 消费者 | 结果 |
|---|---|
| v4l2-ctl / **FFmpeg 6.1.1** / OpenCV `CAP_V4L2` | ✅ 均可直接拉流 |
| OpenCV `CAP_FFMPEG` | ⚠️ 默认打不开（OpenCV 不注册 libavdevice）。解法：先 `ctypes.CDLL(ctypes.util.find_library('avdevice')).avdevice_register_all()` 再打开 |

```sh
v4l2-ctl -d /dev/video3 --stream-mmap --stream-count=20
ffmpeg -f v4l2 -i /dev/video3 -frames:v 30 -f null -
```

> 前提：**没人占着读侧**（`vi2vo_cv` 全链路会占）——需要时给它加一个只写模式（§7）。

---

## 6. 问题速查（踩坑）

| 症状 | 原因 / 办法 |
|---|---|
| 程序一启动就段错误、日志全空 | 漏 `SDK_init()`（user_space 模式必须显式初始化；再查 Makefile 没覆盖 `COMM_SRC`）。排查法：`grep -ac 'SDK init ok' <binary>` |
| 编 ko 时符号全是 `undefined!` | 内核树没跑过 `make modules`、顶层无 Module.symvers → 用 `KBUILD_EXTRA_SYMBOLS=vmlinux.symvers` |
| 程序 rpath 变成 `/../lib` | `-Wl,-rpath,'$$ORIGIN/../lib'` 少了单引号（shell 把 `$ORIGIN` 展平） |
| **`write()` 76 ms/帧（只有 12 fps）** | MMZ 用户态映射非缓存（读仅 105 MB/s）→ 取帧改 `ss_mpi_sys_mmap_cached()` + 读前 `ss_mpi_sys_flush_cache()`（写方向不用） |
| 读侧 `read()` 报 EIO/EBUSY | 本版 v4l2loopback 不支持 `read()` 路径 → 用标准流式：`REQBUFS(mmap) → mmap → QBUF → STREAMON → DQBUF/QBUF` |
| 读侧 `STREAMON` 报 EIO | 必须**等写侧先写出 ≥1 帧**再 STREAMON（内建 30 次重试） |
| 第二个消费者 `REQBUFS` 报 EBUSY | 本版**每方向独占**（1 写 + 1 读）；要给外部程序读就得让 `vi2vo_cv` 让出读侧 |
| `ss_mpi_vo_send_frame` 返回 `0xa00f8007` | = ILLEGAL_PARAM：送帧尺寸 ≠ VO 窗口（1920x1080）→ 用 VI 扩展通道在管线内缩放 |
| 屏幕颜色红蓝互换 | VO 帧标签必须 `YUV_SEMIPLANAR_420`（数据 U 在前）；标 YVU 就会互换 |
| 颜色验证没结论 | **必须用有色彩的实景**：灰场景对 U/V 换序零敏感；判据 = 均匀照明下"白顶灯 + 暖脸"必须同时成立。定位法：程序内 BGR 均值 vs python 直读同指标对照（同向 = 读取段没问题） |
| 进程杀不干净 / 误伤 ssh | 用 `pkill vi2vo_cv`（别用 `pkill -f` 长路径——会误杀自己的 ssh 会话） |
| 崩溃后 MPP 状态异常 | 不要 `rmmod ot_*`，直接重启板子（残留 VB/MMZ 会让下次初始化失败）；强杀进程后先重试一次启动 |

---

## 7. 以后可以做的

1. **开机自启**：把 insmod + 配 eth0 + 起 `vi2vo_cv` 做成 systemd unit / init.d（免掉每次重启的手工配置）。
2. **压时延**：结构不变压不动（§5.3）；要压只能换掉队列重的环节（专用共享内存通道 + 单缓冲）。
3. **给外部消费者读节点**：在 `vi2vo_cv` 上加只写模式（只跑写侧、让出读侧）。
4. **与别的 VI 管线共存**：需把帧源改成"chn0 绑 VPSS 后再挂扩展通道"的形态，并验证 MPP 上下文共存。

---

## 附录：真实硬件 V4L2 节点（需海思开源）

当前节点是虚拟的。要"内核直出帧"的真节点，需要海思提供源码并改造：

| # | 模块 | 需要什么 | 优先级 |
|---|---|---|---|
| 1 | VI 采集驱动 | `ot_vi` 内核源码；加 `video_device` + `vb2_queue` | P0 |
| 2 | MIPI RX | 社区版已开源（`interdrv/mipi_rx`）；改造为 `v4l2_subdev` + media entity | P0 |
| 3 | ISP | 部分开源；迁移为 `v4l2_subdev` 挂入 media graph | P0 |
| 4 | VB / MMZ | 分配器源码 / `vb2_mem_ops` 适配（**最核心改造点**） | P0 |
| 5 | OSAL | 适配层，与海思私有框架共存 | P1 |
| 6 | sensor 驱动 | V4L2 subdev + I2C 内核源码 | P1 |
| 7 | 内核配置 | 打开 `MEDIA_CONTROLLER` 等 + 板级绑定 | P1 |

**结论**：约 **7 个内核模块**的量级（"从零搭一套 V4L2 相机驱动栈"），非应用层可补。
不依赖海思的务实路径：① 维持现状（v4l2loopback，已全链路验证）② 走 UVC（SDK 自带 `sample/uvc_app`，
让主机免驱认成 USB 摄像头）。