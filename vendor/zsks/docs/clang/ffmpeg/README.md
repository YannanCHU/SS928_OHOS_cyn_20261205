# FFmpeg移植

## 1、软硬件环境

* 开发板：zsks-hi3403开发板
* 交叉编译工具链：OHOS (dev) clang version 15.0.4

* 编译链路径：pegasus/os/OpenHarmony/ohos/prebuilts/clang/ohos/linux-x86_64/llvm/bin  
* Python版本：Python-3.13.2
* 移植的ffmpeg版本：FFmpeg-6.0

## 2、安装依赖

* 由于在编译ffmpeg的时候，需要依赖其他第三方软件，因此在编译ffmpeg之前，我们先把它依赖的第三方软件全部交叉编译出来。

### 步骤1：交叉编译v4l2

* 可以参考[v4l2的移植文档](../libv4l2/README.md)的前两章节，完成v4l2的移植工作。

### 步骤2：交叉编译x264

* 在服务器的命令行执行下面的命令，下载源码，配置编译链

```sh
cd pegasus/vendor/opensource/

git clone https://code.videolan.org/videolan/x264.git

cd x264
```

* 修改config.sub文件，在125行添加 linux-ohos* |

![image-20251021144741884](pic/image-20251021144741884.png)

* 执行下面的命令，配置编译环境，对代码进行编译

```sh
CC="/root/pegasus/os/OpenHarmony/prebuilts/clang/ohos/linux-x86_64/llvm/bin/aarch64-unknown-linux-ohos-clang \
  --sysroot=/root/pegasus/os/OpenHarmony/out/hispark_aifly/ipcamera_hispark_aifly_linux/sysroot" \
CXX="/root/pegasus/os/OpenHarmony/prebuilts/clang/ohos/linux-x86_64/llvm/bin/aarch64-unknown-linux-ohos-clang++ \
  --sysroot=/root/pegasus/os/OpenHarmony/out/hispark_aifly/ipcamera_hispark_aifly_linux/sysroot" \
CFLAGS="-march=armv8-a -mfpu=neon" \
./configure \
--host=aarch64-linux-ohos \
--prefix=$(pwd)/install \
--enable-shared

make -j$(nproc) && make install
```

![image-20251021150217681](pic/image-20251021150217681.png)

* 编译成功后会在install目录下生成如下文件

![image-20251021154212147](pic/image-20251021154212147.png)

### 步骤3：交叉编译x265

* 在服务器的命令行执行下面的命令，下载源码

```sh
cd ../

wget https://bitbucket.org/multicoreware/x265_git/downloads/x265_3.5.tar.gz

tar xf x265_3.5.tar.gz

rm x265_3.5.tar.gz

cd x265_3.5
```

![image-20251021154533551](pic/image-20251021154533551.png)

![image-20251021154614257](pic/image-20251021154614257.png)

* 将下面内容添加到  build/aarch64-linux/crosscompile.cmake文件中
* 注意：里面的库、头文件等的绝对路径请根据自己服务器的实际情况进行修改。

```sh
# =============================================================================
# CMake Cross-Compile Toolchain File for HiSilicon SS928V100 (OpenHarmony)
# Architecture: aarch64-linux-ohos
# =============================================================================

# 目标系统配置
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)
set(CMAKE_SYSTEM_VERSION 1)

# =============================================================================
# 编译器配置 (请根据实际路径调整)
# =============================================================================
set(TOOLCHAIN_ROOT "/root/pegasus/os/OpenHarmony/prebuilts/clang/ohos/linux-x86_64/llvm")
set(SYSROOT "/root/pegasus/os/OpenHarmony/out/hispark_aifly/ipcamera_hispark_aifly_linux/sysroot")

# C 编译器
set(CMAKE_C_COMPILER "${TOOLCHAIN_ROOT}/bin/aarch64-unknown-linux-ohos-clang")
set(CMAKE_C_COMPILER_TARGET "aarch64-unknown-linux-ohos")

# C++ 编译器
set(CMAKE_CXX_COMPILER "${TOOLCHAIN_ROOT}/bin/aarch64-unknown-linux-ohos-clang++")
set(CMAKE_CXX_COMPILER_TARGET "aarch64-unknown-linux-ohos")

# 汇编器
set(CMAKE_ASM_COMPILER "${TOOLCHAIN_ROOT}/bin/aarch64-unknown-linux-ohos-clang")

# 归档工具
set(CMAKE_AR "${TOOLCHAIN_ROOT}/bin/llvm-ar")
set(CMAKE_RANLIB "${TOOLCHAIN_ROOT}/bin/llvm-ranlib")
set(CMAKE_STRIP "${TOOLCHAIN_ROOT}/bin/llvm-strip")
set(CMAKE_OBJCOPY "${TOOLCHAIN_ROOT}/bin/llvm-objcopy")
set(CMAKE_NM "${TOOLCHAIN_ROOT}/bin/llvm-nm")

# =============================================================================
# 搜索路径配置
# =============================================================================
# 只搜索目标系统的路径，避免混入宿主机的库
set(CMAKE_FIND_ROOT_PATH ${SYSROOT})
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)    # 使用宿主机的可执行文件
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)     # 只搜索目标系统的库
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)     # 只搜索目标系统的头文件
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)     # 只搜索目标系统的 package

# =============================================================================
# 编译标志
# =============================================================================
# 基础 C 标志
set(CMAKE_C_FLAGS_INIT 
    "--sysroot=${SYSROOT} -fPIC -march=armv8-a"
)

# C++ 标志
set(CMAKE_CXX_FLAGS_INIT 
    "--sysroot=${SYSROOT} -fPIC -march=armv8-a -std=c++11"
)

# 汇编标志
set(CMAKE_ASM_FLAGS_INIT 
    "--sysroot=${SYSROOT} -fPIC"
)

# 链接标志
set(CMAKE_EXE_LINKER_FLAGS_INIT 
    "--sysroot=${SYSROOT} -Wl,--allow-shlib-undefined -Wl,-allow-multiple-definition"
)

set(CMAKE_SHARED_LINKER_FLAGS_INIT 
    "--sysroot=${SYSROOT} -Wl,--allow-shlib-undefined -Wl,-allow-multiple-definition"
)

set(CMAKE_MODULE_LINKER_FLAGS_INIT 
    "--sysroot=${SYSROOT} -Wl,--allow-shlib-undefined -Wl,-allow-multiple-definition"
)

# =============================================================================
# 其他配置
# =============================================================================
# 启用位置无关代码 (共享库必需)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# 禁用 rpath (交叉编译通常不需要)
set(CMAKE_SKIP_RPATH ON)
set(CMAKE_SKIP_INSTALL_RPATH ON)

# 设置默认构建类型为 Release
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# 打印配置信息 (调试用)
message(STATUS "Cross-compiling for: ${CMAKE_SYSTEM_PROCESSOR}-${CMAKE_SYSTEM_NAME}")
message(STATUS "Sysroot: ${SYSROOT}")
message(STATUS "C Compiler: ${CMAKE_C_COMPILER}")
message(STATUS "C++ Compiler: ${CMAKE_CXX_COMPILER}")
```

* 在服务器的命令行执行下面的命令，配置编译选项

```sh
cd /root/pegasus/vendor/opensource/x265_3.5

cmake ./source \
  -G "Unix Makefiles" \
  -DCMAKE_SYSTEM_NAME=Linux \
  -DCMAKE_SYSTEM_PROCESSOR=aarch64 \
  -DCMAKE_SYSTEM_VERSION=ohos \
  -DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER \
  -DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=ONLY \
  -DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=ONLY \
  -DCMAKE_INSTALL_PREFIX="$(pwd)/install" \
  -DENABLE_SHARED=ON \
  -DENABLE_PIC=ON \
  -DHIGH_BIT_DEPTH=ON \
  -DEXPORT_C_API=ON \
  -DENABLE_ASSEMBLY=OFF \
  -Wno-dev
  
make -j$(nproc) && make install
```

* 编译完成后，会在install目录下生成如下文件

![image-20251021161216433](pic/image-20251021161216433.png)

## 3、交叉编译FFmpeg

### 步骤1：下载源码

* 在服务器的命令行执行下面的命令，下载ffmpeg源码

```sh
cd ../

git clone -b release/6.0 https://gitee.com/zhongshankuangshi/ffmpeg.git

cd ffmpeg
```

### 步骤2：环境变量配置

* 注意这里出现的决定路径的地址，请根据自己服务器的具体情况进行修改。

```sh
export CC=/root/pegasus/os/OpenHarmony/prebuilts/clang/ohos/linux-x86_64/llvm/bin/aarch64-unknown-linux-ohos-clang
export CXX=/root/pegasus/os/OpenHarmony/prebuilts/clang/ohos/linux-x86_64/llvm/bin/aarch64-unknown-linux-ohos-clang++
export AR=/root/pegasus/os/OpenHarmony/prebuilts/clang/ohos/linux-x86_64/llvm/bin/llvm-ar
export LD=/root/pegasus/os/OpenHarmony/prebuilts/clang/ohos/linux-x86_64/llvm/bin/lld
export RANLIB=/root/pegasus/os/OpenHarmony/prebuilts/clang/ohos/linux-x86_64/llvm/bin/llvm-ranlib
export STRIP=/root/pegasus/os/OpenHarmony/prebuilts/clang/ohos/linux-x86_64/llvm/bin/llvm-strip

export PKG_CONFIG_PATH="/root/pegasus/vendor/opensource/x264/install/lib/pkgconfig:$PKG_CONFIG_PATH"
export CXXFLAGS="-I/root/pegasus/vendor/opensource/x264/install/include $CXXFLAGS"
export LDFLAGS="-L/root/pegasus/vendor/opensource/x264/install/lib $LDFLAGS"

export PKG_CONFIG_PATH="/root/pegasus/vendor/opensource/x265_3.5/install/lib/pkgconfig:$PKG_CONFIG_PATH"
export CXXFLAGS="-I/root/pegasus/vendor/opensource/x265_3.5/install/include $CXXFLAGS"
export LDFLAGS="-L/root/pegasus/vendor/opensource/x265_3.5/install/lib $LDFLAGS"

export PKG_CONFIG_PATH="/root/pegasus/vendor/opensource/v4l-utils/install/lib/pkgconfig:$PKG_CONFIG_PATH"
export CXXFLAGS="-I/root/pegasus/vendor/opensource/v4l-utils/install/include $CXXFLAGS"
export LDFLAGS="-L/root/pegasus/vendor/opensource/v4l-utils/install/lib $LDFLAGS"
```

### 步骤3：修改相关编译脚本

* 在pegasus/platform/ss928v100_clang/smp/a55_linux/mpp/sample/common/makefile的第4行，添加一个fPIC选项到CFLAGS，如下图所示：

![image-20251022142837408](pic/image-20251022142837408.png)

* 然后进入到pegasus/platform/ss928v100_clang/smp/a55_linux/mpp/sample/common目录下，执行 make clean && make 命令，重新生成.o文件
* 注意：请根据自己服务器的实际情况修改里面的绝对路径

```sh
export PATH=/root/pegasus/os/OpenHarmony/prebuilts/clang/ohos/linux-x86_64/llvm/bin:$PATH

export SYSROOT_PATH=/root/pegasus/os/OpenHarmony/out/hispark_aifly/ipcamera_hispark_aifly_linux/sysroot

cd /root/pegasus/platform/ss928v100_clang/smp/a55_linux/mpp/sample/common

make clean && make 
```

* 在ffmpeg目录下创建一个build_ffmpeg.sh脚本，把下面的内容复制进去

* 注意：请根据自己服务器的实际情况修改里面的绝对路径

![image-20251022150910879](pic/image-20251022150910879.png)

```sh
#!/usr/bin/env bash
set -euo pipefail

# 安全目标：
# - 禁止 TEXTREL（避免运行时写代码段/触发 W^X / mprotect 检查）
# - 禁止可执行栈
# - 只链接必要库，避免把 out/lib 里所有 .a/.so 无脑塞进共享库
#
# 使用方式（示例）：
#   chmod +x build_ffmpeg_safe.sh
#   ./build_ffmpeg_safe.sh
#
# 你可以通过环境变量覆盖路径（不改脚本也能用）：
#   TOOLCHAIN_ROOT=... SYSROOT=... HISI_SDK_BASE=... ./build_ffmpeg_safe.sh

fail() { echo "✗ $*" >&2; exit 1; }
info() { echo "✓ $*"; }

TOOLCHAIN_ROOT="${TOOLCHAIN_ROOT:-/root/pegasus/os/OpenHarmony/prebuilts/clang/ohos/linux-x86_64/llvm}"
CROSS_PREFIX="${CROSS_PREFIX:-aarch64-unknown-linux-ohos}"
SYSROOT="${SYSROOT:-/root/pegasus/os/OpenHarmony/out/hispark_aifly/ipcamera_hispark_aifly_linux/sysroot}"

HISI_SDK_BASE="${HISI_SDK_BASE:-/root/pegasus/platform/ss928v100_clang/smp/a55_linux}"
HISI_MPP_BASE="${HISI_MPP_BASE:-${HISI_SDK_BASE}/mpp}"
HISI_COMMON_DIR="${HISI_COMMON_DIR:-${HISI_SDK_BASE}/mpp/sample/common}"

X264_PREFIX="${X264_PREFIX:-/root/pegasus/vendor/opensource/x264/install}"
X265_PREFIX="${X265_PREFIX:-/root/pegasus/vendor/opensource/x265_3.5/install}"
V4L2_PREFIX="${V4L2_PREFIX:-/root/pegasus/vendor/opensource/v4l-utils/install}"

WORK_DIR="$(pwd)"
FFMPEG_SRC="${FFMPEG_SRC:-../ffmpeg}"
PREFIX="${PREFIX:-${WORK_DIR}/install}"

CC="${CC:-${TOOLCHAIN_ROOT}/bin/${CROSS_PREFIX}-clang}"
CXX="${CXX:-${TOOLCHAIN_ROOT}/bin/${CROSS_PREFIX}-clang++}"
AR="${AR:-${TOOLCHAIN_ROOT}/bin/llvm-ar}"
RANLIB="${RANLIB:-${TOOLCHAIN_ROOT}/bin/llvm-ranlib}"
STRIP="${STRIP:-${TOOLCHAIN_ROOT}/bin/llvm-strip}"

export CC CXX AR RANLIB STRIP

# OpenHarmony/OHOS 工具链在很多项目里要求显式传 target + sysroot。
# 否则像 FFmpeg 这种 configure 测试“能否链接可执行文件”时，会报：
#   "<clang> is unable to create an executable file. C compiler test failed."
TARGET_TRIPLE="${TARGET_TRIPLE:-${CROSS_PREFIX}}"
CC_OHOS="${CC_OHOS:-${CC} --target=${TARGET_TRIPLE} --sysroot=${SYSROOT}}"
CXX_OHOS="${CXX_OHOS:-${CXX} --target=${TARGET_TRIPLE} --sysroot=${SYSROOT}}"

command -v "$CC" >/dev/null 2>&1 || fail "找不到 CC: $CC"
command -v "$CXX" >/dev/null 2>&1 || fail "找不到 CXX: $CXX"
[ -d "$SYSROOT" ] || fail "SYSROOT 不存在: $SYSROOT"
[ -d "$HISI_COMMON_DIR" ] || fail "HISI_COMMON_DIR 不存在: $HISI_COMMON_DIR"

SDK_LIB_DIR="${SDK_LIB_DIR:-${WORK_DIR}/hisi_sdk_lib}"
mkdir -p "$SDK_LIB_DIR"

ALL_SDK_LIB_DIRS=(
  "${HISI_MPP_BASE}/out/lib"
  "${HISI_MPP_BASE}/out/lib/svp_npu"
  "${HISI_COMMON_DIR}"
)

# 仅链接“确实需要”的库（白名单）
# 说明：
# - 这里不要把 out/lib 里所有库都链进来，尤其是 .a，极易引入非 PIC -> TEXTREL
# - 如缺库导致 undefined symbol，再按报错把所需库加入白名单（优先 .so）
HISI_LIB_ALLOWLIST=(
  securec
  ot_base
  ot_osal
  ot_sys
  ot_chnl
  ot_rgn
  ot_gdc
  ot_vgs
  ot_dis
  ot_vpp
  ot_vi
  ot_isp
  ot_vpss
  ot_vo
  ot_vedu
  ot_rc
  ot_venc
  ot_h264e
  ot_h265e
  ot_jpege
  ot_jpegd
  ot_vfmw
  ot_vdec
  ot_irq
  ot_mpi_isp
  ss_ive
  ss_dpu_rect
  ss_dpu_match
  ss_mau
  svp_acl
  ot_aio
  ot_ai
  ot_ao
  ot_aenc
  ot_adec
  ot_acodec
  ot_pwm
  ot_piris
  ss_mpi
  ss_hdmi
  ss_isp
  ss_ae
  ss_awb
  ss_voice_engine
  ss_calcflicker
  sns_hy_s0603
  sns_os08a20
  sns_os04a10
  sns_imx347_slave
  sns_sc450ai
  sns_sc450ai_2l
  ot_sensor_i2c
  ss_extend_stats
  ss_ir_auto
  ss_bnr
  ss_acs
  ss_drc
  ss_dehaze
  ss_ldci
  ss_crb
  protobuf-c
  ss_upvqe
  ss_dnvqe
)

export PKG_CONFIG_PATH="${X264_PREFIX}/lib/pkgconfig:${X265_PREFIX}/lib/pkgconfig:${V4L2_PREFIX}/lib/pkgconfig:${PKG_CONFIG_PATH:-}"

# 直接写死板端部署目录的绝对 rpath，避免 configure 的 eval 把 "$ORIGIN" 展开出各种问题。
# 如你的实际部署目录不同，用环境变量覆盖：
#   TARGET_RPATH_DIR=/mnt/ffmpeg/ffmpeg_install/lib TARGET_RPATH_NPU_DIR=/mnt/ffmpeg/lib/svp_npu ./build_ffmpeg_safe.sh
TARGET_RPATH_DIR="${TARGET_RPATH_DIR:-/usr/lib}"
TARGET_RPATH_NPU_DIR="${TARGET_RPATH_NPU_DIR:-/usr/lib/svp_npu}"
ABS_RPATH_FLAGS=(
  "-Wl,-rpath,${TARGET_RPATH_DIR}"
  "-Wl,-rpath,${TARGET_RPATH_NPU_DIR}"
  "-Wl,--enable-new-dtags"
)

readelf_textrel_check() {
  local f="$1"
  if readelf -dW "$f" 2>/dev/null | grep -qiE 'TEXTREL'; then
    echo "检测到 TEXTREL（不安全）：$f" >&2
    readelf -dW "$f" | grep -iE 'textrel|flags' >&2 || true
    return 1
  fi
  return 0
}

readelf_stack_check() {
  local f="$1"
  # 期望 GNU_STACK 是 RW（非可执行栈），如果出现 RWE 则失败
  if readelf -lW "$f" 2>/dev/null | grep -qE 'GNU_STACK.*RWE'; then
    echo "检测到可执行栈（不安全）：$f" >&2
    readelf -lW "$f" | grep -nE 'GNU_STACK|LOAD' >&2 || true
    return 1
  fi
  return 0
}

build_hisi_sdk_init_so() {
  info "重新编译 common 目录目标文件（确保 -fPIC 生效）"
  # common 目录源码会引用 mpp/out/include 下的头文件（例如 ot_common.h）。
  # 这里显式把必要 include 路径注入到 make，避免因为 Makefile.param/环境差异导致缺头文件。
  local common_includes=(
    "-I${HISI_MPP_BASE}/out/include"
    "-I${HISI_MPP_BASE}/include"
    "-I${HISI_SDK_BASE}/include"
    "-I${HISI_COMMON_DIR}"
  )
  ( cd "$HISI_COMMON_DIR" && \
    make clean && \
    make CFLAGS+=" -fPIC $(printf '%s ' "${common_includes[@]}")" )

  local objs=()
  [ -f "${HISI_COMMON_DIR}/sdk_init.o" ] || fail "缺少 ${HISI_COMMON_DIR}/sdk_init.o"
  [ -f "${HISI_COMMON_DIR}/sdk_exit.o" ] || fail "缺少 ${HISI_COMMON_DIR}/sdk_exit.o"
  objs+=("${HISI_COMMON_DIR}/sdk_init.o" "${HISI_COMMON_DIR}/sdk_exit.o")

  # 如你确实需要把更多 .o 放进 so，可以保留，但更推荐只放必要初始化代码
  # 这里默认把 common 目录下其余 .o 也加进来（与原脚本行为一致），并用 -z,text 让非 PIC 直接报错
  while IFS= read -r -d '' obj; do
    case "$(basename "$obj")" in
      sdk_init.o|sdk_exit.o) : ;;
      *) objs+=("$obj") ;;
    esac
  done < <(find "$HISI_COMMON_DIR" -maxdepth 1 -name '*.o' -print0)

  local link_libs=()
  for lib in "${HISI_LIB_ALLOWLIST[@]}"; do
    link_libs+=("-l${lib}")
  done

  local out="${SDK_LIB_DIR}/libhisi_sdk_init.so"
  rm -f "$out"

  info "生成 ${out}（禁止 TEXTREL，禁止可执行栈）"
  # 关键点：
  # -Wl,-z,text      : 禁止 text relocation，出现非 PIC 直接失败并点名
  # -Wl,-z,noexecstack: 禁止可执行栈
  # -Wl,-z,relro -Wl,-z,now: 基础加固（可选，但一般安全无副作用）
  # 关键：使用 --no-as-needed 强制把 SDK 库写入 DT_NEEDED，
  # 否则链接器可能因为 --as-needed 优化掉“看起来没被直接引用”的库，导致板端报 Error relocating symbol not found。
  $CC_OHOS -shared -fPIC \
    -o "$out" \
    "${objs[@]}" \
    $(printf -- "-L%s " "${ALL_SDK_LIB_DIRS[@]}") \
    -Wl,--no-as-needed \
    "${link_libs[@]}" \
    -Wl,--as-needed \
    -lpthread -lm -ldl -lrt -lstdc++ \
    -Wl,--allow-shlib-undefined \
    -Wl,-allow-multiple-definition \
    -Wl,-z,text \
    -Wl,-z,noexecstack \
    -Wl,-z,relro -Wl,-z,now \
    "${ABS_RPATH_FLAGS[@]}"

  readelf_textrel_check "$out" || fail "libhisi_sdk_init.so 仍然含 TEXTREL，请按链接报错定位非 PIC 输入"
  readelf_stack_check "$out" || fail "libhisi_sdk_init.so 存在可执行栈"
  info "libhisi_sdk_init.so 通过安全检查"
}

configure_ffmpeg() {
  [ -x "${FFMPEG_SRC}/configure" ] || fail "找不到 FFmpeg configure: ${FFMPEG_SRC}/configure"

  # 仅对 ffmpeg 本身：同样禁止可执行栈 / relro/now
  local extra_cflags="--sysroot=${SYSROOT} -fPIC -I${HISI_COMMON_DIR} -I${HISI_MPP_BASE}/out/include -DHISI_SDK_ENABLED"
  local extra_ldflags="--sysroot=${SYSROOT} -L${SDK_LIB_DIR}"
  for d in "${ALL_SDK_LIB_DIRS[@]}"; do
    extra_ldflags+=" -L${d}"
  done
  extra_ldflags+=" -Wl,-z,noexecstack -Wl,-z,relro -Wl,-z,now"
  extra_ldflags+=" -Wl,--allow-shlib-undefined -Wl,-allow-multiple-definition"
  # 让 ffmpeg 优先从自身同目录加载依赖库（板端部署更稳）
  extra_ldflags+=" ${ABS_RPATH_FLAGS[*]}"

  # 注意：这里不再把 out/lib 里所有库塞进来，只链接你真正需要的 hisi 初始化库；
  # 其它依赖由 ffmpeg 在 link 阶段按需解析（若报 undefined，再把需要的库加入 allowlist 或按需加到 extra_ldflags）
  extra_ldflags+=" -lhisi_sdk_init -lpthread -lm -ldl -lrt -lstdc++"

  info "配置 FFmpeg（输出安装到 ${PREFIX}）"
  ( cd "$WORK_DIR" && \
    "${FFMPEG_SRC}/configure" \
      --prefix="$PREFIX" \
      --arch=aarch64 \
      --target-os=linux \
      --enable-cross-compile \
      --disable-x86asm \
      --disable-static \
      --enable-shared \
      --cc="$CC_OHOS" \
      --cxx="$CXX_OHOS" \
      --strip="$STRIP" \
      --ld="$CXX" \
      --sysroot="$SYSROOT" \
      --enable-libx264 \
      --enable-libx265 \
      --enable-gpl \
      --enable-encoder=h264_ss928 \
      --enable-encoder=h265_ss928 \
      --enable-encoder=mjpeg_ss928 \
      --enable-decoder=h264_ss928 \
      --enable-decoder=h265_ss928 \
      --enable-decoder=mjpeg_ss928 \
      --extra-cflags="$extra_cflags" \
      --extra-ldflags="$extra_ldflags" \
  )
}

build_ffmpeg() {
  info "开始编译并安装 FFmpeg"
  make -j"$(nproc)"
  make install

  # 基础安全自检：ffmpeg 可执行栈不应为 RWE
  local ff="${PREFIX}/bin/ffmpeg"
  if [ -f "$ff" ]; then
    readelf_stack_check "$ff" || fail "ffmpeg 存在可执行栈"
    info "ffmpeg 通过可执行栈检查"
  else
    info "未找到安装后的 ffmpeg（${ff}），跳过自检"
  fi
}

main() {
  info "TOOLCHAIN_ROOT=${TOOLCHAIN_ROOT}"
  info "SYSROOT=${SYSROOT}"
  info "HISI_COMMON_DIR=${HISI_COMMON_DIR}"
  info "SDK_LIB_DIR=${SDK_LIB_DIR}"
  info "PREFIX=${PREFIX}"

  build_hisi_sdk_init_so
  configure_ffmpeg
  build_ffmpeg

  info "完成。若板端仍报错，优先检查安装目录下所有 .so 是否含 TEXTREL。"
}

main "$@"
```

### 步骤4：编译ffmpeg

* 在服务器的命令行，执行下面的命令，进行编译ffmpeg前的配置

```sh
chmod +x build_ffmpeg.sh

./build_ffmpeg.sh
```

* 在服务器的命令行，执行下面的命令，进行ffmpeg的编译

```sh
make -j$(nproc) && make install
```

* 编译完成之后，会在install目录下生成下面的内容

![image-20251022151320279](pic/image-20251022151320279.png)

* 并且在ffmpeg目录下生成一个hisi_sdk_lib的文件夹，里面有一个libhisi_sdk_init.so库

![image-20251022151540301](pic/image-20251022151540301.png)

### 步骤5：编译sample

* 在服务器的命令行，执行下面的命令，分别编译ffmpeg和hisi目录下的编解码案例

```sh
cd sample/ffmpeg

make 

cd ../hisi

make
```





## 4、板端验证

### 步骤1：配置板端环境

* 1、确保开发板已经烧录OpenHarmony操作系统
* 2、使用网线将开发板与你的电脑进行连接，确保二者处于同一局域网内
* 3、配置开发板的IP地址，并确保开发板与电脑能够互相ping通

```sh
# 注意：这里的eth0的IP地址，请根据自己的网络IP网段进行合理配置
ifconfig eth0 192.168.100.100

# 添加权限
echo 0 9999999 > /proc/sys/net/ipv4/ping_group_range
```

![image-20251010094441549](pic/image-20251010094441549.png)

### 步骤2：准备ffmpeg依赖文件

* 1、将第2章交叉编译生成的v4l2、x264、x265的install目录，下载并拷贝到NFS挂载目录
* 2、将第三章交叉编译ffmpeg生成的install目录，下载并拷贝到NFS挂载目录
* 3、将第三章步骤5，编译好后的sample目录，下载并拷贝到NFS挂载目录
* 4、将libhisi_sdk_init.so下载并拷贝到ffmpeg_install/lib/目录下
* 5、将mpp/out/lib下载并拷贝到NFS挂载目录

![image-20251022162128690](pic/image-20251022162128690.png)

![image-20251022164347161](pic/image-20251022164347161.png)

* 6、在开发板的命令行终端执行下面的命令，将电脑的nfs目录挂载到开发板的/mnt目录下（注意：这里请根据自己的IP地址及NFS配置进行合理的修改）

```sh
mount -o nolock,addr=192.168.100.10 -t nfs 192.168.100.10:/d/nfs /mnt
```

![image-20251022162847658](pic/image-20251022162847658.png)

* 因为我这里对每个库进行了打包，所以当我们把NFS挂载上后，需要对这些库进行解压才能正常使用

![image-20251022163123950](pic/image-20251022163123950.png)

* 7、在开发板的命令行终端执行下面的命令，配置各个库的环境变量

```sh
export PATH=/mnt/ffmpeg/ffmpeg_install/bin:$PATH
export LD_LIBRARY_PATH=/mnt/ffmpeg/ffmpeg_install/lib:/mnt/ffmpeg/lib:/mnt/ffmpeg/lib/svp_npu:$LD_LIBRARY_PATH
export LD_LIBRARY_PATH=/mnt/ffmpeg/v4l2_install/lib:$LD_LIBRARY_PATH
export LD_LIBRARY_PATH=/mnt/ffmpeg/x264_install/lib:$LD_LIBRARY_PATH
export LD_LIBRARY_PATH=/mnt/ffmpeg/x265_install/lib:$LD_LIBRARY_PATH

chmod +x /mnt/ffmpeg/ffmpeg_install/bin/*
```

### 步骤3：测试ffmpeg是否正常工作

* 在开发板的命令行，执行下面的命令，获取ffmpeg的版本号

```sh
cd /mnt/ffmpeg/ffmpeg_install/bin/

ffmpeg -version
```

<img src="pic/image-20251022170611820.png" alt="image-20251022170611820" style="zoom:50%;" />

### 步骤4：测试sample案例

* 注意：sample/hisi/目录下的是调用了海思硬件编解码模块，实现了硬件加速。sample/ffmpeg/目录下就是调用了ffmpeg的原始编解码接口。
* 在开发板的命令行终端执行下面的命令，运行相关程序

```sh
cd /mnt/ffmpeg/sample/hisi

chmod +x *

# hisi编码
./hisi_264venc  /dev/video0  h264_ss928  640 480 30

cd /mnt/ffmpeg/sample/ffmpeg

chmod +x *
# ffmpeg编码
./264enc /dev/video0 640 480 30
```

![image-20251022175239062](pic/image-20251022175239062.png)

![image-20251022175457018](pic/image-20251022175457018.png)

* 在开发板的命令行分步执行下面的命令，测试解码案例

```sh
cd /mnt/ffmpeg/sample/hisi 

# hisi解码
./hisi_264vdec h264_ss928_output.h264  output

# ffmpeg解码
./264dec libx264_output.h264  output
```

![image-20251022175651926](pic/image-20251022175651926.png)

![image-20251022175749466](pic/image-20251022175749466.png)

* 如果想在自己的代码中使用ffmpeg调用hisi的硬件编解码模块，可以使用avcodec_find_decoder_by_name接口来实现

```c
avcodec_find_decoder_by_name("h264ss928");

avcodec_find_decoder_by_name("h265_ss928");

avcodec_find_decoder_by_name("mjpeg_ss928");

avcodec_find_encoder_by_name("h264_ss928");

avcodec_find_encoder_by_name("h265_ss928");

avcodec_find_encoder_by_name("mjpeg_ss928");
```

## 5、海思硬件编解码与ffmpeg原生编解码对比

* decoder

| 数据/解码器         | h264                  | h264_ss928            | hevc                  | h265_ss928            | mjpeg                 | mjpeg_ss928           |
| ------------------- | --------------------- | --------------------- | --------------------- | --------------------- | --------------------- | --------------------- |
| 视频参数            | 1920x1080<br />@30FPS | 1920x1080<br />@30FPS | 1920x1080<br />@30FPS | 1920x1080<br />@30FPS | 1920x1080<br />@30FPS | 1920x1080<br />@30FPS |
| 总处理帧数          | 85                    | 207                   | 21                    | 221                   | 125                   | 217                   |
| 总解码时间(ms)      | 4547.785              | 8592.903              | 4566.406              | 9147.614              | 3020.907              | 93398.829             |
| 总发送时间(ms)      |                       |                       | 4566.203              | 8168.024(89.3%)       |                       | 9007.92               |
| 总接收时间(ms)      |                       |                       | 0.203                 | 1004.696(10.7%)       |                       | 335.712               |
| 平均解码时间(ms/帧) | 53.503                | 41.512                | 217.448               | 41.401                | 20.167                | 43.036                |
| 平均发送时间(ms/帧) |                       |                       | 217.438               | 36.959                |                       |                       |
| 平均接收时间(ms/帧) |                       |                       | 0.01                  | 4.546                 |                       |                       |
| 最短解码时间(ms)    | 0.036                 | 40.653                | 191.937               | 40.699                | 22.408                | 40.909                |
| 最长解码时间(ms)    | 74.43                 | 42.67                 | 307.397               | 44.188                | 26.027                | 83.292                |
| 时间差值(ms)        | 12.534                |                       | 115.46                | 3.489                 | 3.599                 | 42.383                |
| 解码帧率(FPS)       | 18.69                 | 24.09                 | 4.6                   | 24.15                 | 41.38                 | 23.24                 |
| 每秒处理像素（MP/s) |                       |                       | 9.54                  | 50.09                 | 19.09                 | 12.52                 |

* encoder

| 数据/编码器                   | libx264                  | h264_ss928            | libx265               | h265_ss928            | mjpeg                 | mjpeg_ss928           |
| ----------------------------- | ------------------------ | --------------------- | --------------------- | --------------------- | --------------------- | --------------------- |
| 视频参数                      | 1920x1080<br />@30FPS    | 1920x1080<br />@30FPS | 1920x1080<br />@30FPS | 1920x1080<br />@30FPS | 1920x1080<br />@30FPS | 1920x1080<br />@30FPS |
| 总处理帧数                    | 85                       | 208                   | 21                    | 222                   | 114                   | 218                   |
| 总耗时(s)                     | 30.45                    | 14.05                 | 41.62                 | 15.56                 | 16.36                 | 15.1                  |
| 平均FPS                       | 11.19                    | 14.8                  | 0.5                   | 14.27                 | 6.97                  | 14.44                 |
| 平均格式转换时间(ms/帧)       | 3                        | 65.22                 | 11.52                 | 66.91                 | 51.11                 | 66.17                 |
| 平均编码时间(ms/帧)           | 342.35                   | 2.25                  | 1957.39               | 3.07                  | 89.4                  | 2.99                  |
| 编码效率(编码时间/理论帧间隔) | 1027.05%                 | 6.74%                 | 5872.18%              | 9.20%                 | 268.21%               | 8.97%                 |
| 总编码时间(s)                 | 29.01                    | 0.47                  | 41.11                 | 0.68                  | 10.19                 | 0.65                  |
| 总转换时间(s)                 | 0.95                     | 13.57                 | 0.24                  | 14.85                 | 5.83                  | 14.43                 |
| 输出文件大小(MB)              | 1.26                     |                       | 0.32                  | 13.28                 | 17.44                 | 11.86                 |
| 压缩比                        | 39.29:1                  |                       | 192.04：1             | 49.60：1              | 19.39：1              | 54.52：1              |
| 平均码率(kbps)                | 347.13                   |                       | 65.39                 | 7158.57               | 8941.11               | 6589.71               |
| 性能评级                      | 极高压缩率，编码需要优化 | 编码优秀              | 压缩良好，编码不足    | 编码优秀              | 需优化                | 优秀                  |
