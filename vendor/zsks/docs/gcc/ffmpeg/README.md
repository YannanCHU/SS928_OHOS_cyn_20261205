# FFmpeg移植

## 1、软硬件环境

* 开发板：海鸥派
* 交叉编译工具链：openEuler aarch64 GCC（`aarch64-openeuler-linux-gnu-gcc`）

* 编译链路径：`/root/openeuler_gcc_arm64le/bin` （根据实际修改）
* Python版本：Python-3.13.2
* 移植的ffmpeg版本：FFmpeg-6.0

## 2、安装依赖

* 由于在编译ffmpeg的时候，需要依赖其他第三方软件，因此在编译ffmpeg之前，我们先把它依赖的第三方软件全部交叉编译出来。

### 步骤1：交叉编译v4l2

* 可以参考[v4l2的移植文档](../libv4l2/README.md)的前两章节，完成v4l2的移植工作。

### 步骤2：交叉编译x264

* 在服务器的命令行执行下面的命令，下载源码，配置编译链

```sh
cd /root/pegasus/vendor/opensource/
git clone https://code.videolan.org/videolan/x264.git
cd x264


 wget -O config.guess 'http://git.savannah.gnu.org/gitweb/?p=config.git;a=blob_plain;f=config.guess;hb=HEAD'
 wget -O config.sub 'http://git.savannah.gnu.org/gitweb/?p=config.git;a=blob_plain;f=config.sub;hb=HEAD'

TOOLCHAIN_BIN="/root/openeuler_gcc_arm64le/bin"
CROSS_PREFIX="aarch64-openeuler-linux-gnu"
SYSROOT="$(${TOOLCHAIN_BIN}/${CROSS_PREFIX}-gcc --print-sysroot 2>/dev/null || true)"
SYSROOT="${SYSROOT:-/root/openeuler_gcc_arm64le/aarch64-openeuler-linux-gnu/sysroot}"

CC="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-gcc --sysroot=${SYSROOT}" \
CXX="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-g++ --sysroot=${SYSROOT}" \
CFLAGS="-march=armv8-a" \
./configure \
    --host=aarch64-openeuler-linux-gnu \
    --prefix=$(pwd)/install \
    --enable-shared \
    --disable-cli

make -j$(nproc) && make install
```

![image-20260429165209703](./pic/image-20260429165209703.png)

* 编译成功后会在install目录下生成如下文件

![image-20260429165227713](./pic/image-20260429165227713.png)

### 步骤3：交叉编译x265

* 在服务器的命令行执行下面的命令，下载源码

```sh
cd ../
wget https://bitbucket.org/multicoreware/x265_git/downloads/x265_3.5.tar.gz

#如果下载不成功尝试：
#打开浏览器访问：https://mirrors.tuna.tsinghua.edu.cn/debian/pool/main/x/x265/
#找到文件 x265_3.5.orig.tar.gz
#下载到本地电脑。

tar xf x265_3.5.tar.gz
cd x265_3.5
```

* 将下面内容添加到  build/aarch64-linux/crosscompile.cmake文件中
* 注意：里面的库、头文件等的绝对路径请根据自己服务器的实际情况进行修改。

```sh
# crosscompile.cmake for x265 (openEuler GCC aarch64)
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

# ====== 你的工具链路径（按实际修改）======
set(TOOLCHAIN_BIN "/root/openeuler_gcc_arm64le/bin")
set(CROSS_PREFIX "aarch64-openeuler-linux-gnu")

# ====== 你的 sysroot（按实际修改）======
set(CMAKE_SYSROOT "/root/openeuler_gcc_arm64le/aarch64-openeuler-linux-gnu/sysroot")

# compilers
set(CMAKE_C_COMPILER   "${TOOLCHAIN_BIN}/${CROSS_PREFIX}-gcc")
set(CMAKE_CXX_COMPILER "${TOOLCHAIN_BIN}/${CROSS_PREFIX}-g++")
set(CMAKE_ASM_COMPILER "${TOOLCHAIN_BIN}/${CROSS_PREFIX}-gcc")

# binutils
set(CMAKE_AR     "${TOOLCHAIN_BIN}/${CROSS_PREFIX}-ar")
set(CMAKE_RANLIB "${TOOLCHAIN_BIN}/${CROSS_PREFIX}-ranlib")
set(CMAKE_STRIP  "${TOOLCHAIN_BIN}/${CROSS_PREFIX}-strip")
set(CMAKE_NM     "${TOOLCHAIN_BIN}/${CROSS_PREFIX}-nm")
set(CMAKE_LINKER "${TOOLCHAIN_BIN}/${CROSS_PREFIX}-ld")

# ====== 关键：只在目标根路径里找库/头文件，避免混入宿主机 ======
set(CMAKE_FIND_ROOT_PATH "${CMAKE_SYSROOT}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

# ====== flags（保证 PIC + 明确 sysroot）======
set(CMAKE_C_FLAGS_INIT   "--sysroot=${CMAKE_SYSROOT} -fPIC -march=armv8-a")
set(CMAKE_CXX_FLAGS_INIT "--sysroot=${CMAKE_SYSROOT} -fPIC -march=armv8-a")
set(CMAKE_ASM_FLAGS_INIT "--sysroot=${CMAKE_SYSROOT} -fPIC")

set(CMAKE_EXE_LINKER_FLAGS_INIT    "--sysroot=${CMAKE_SYSROOT}")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "--sysroot=${CMAKE_SYSROOT}")

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# （可选）如果你担心复用缓存导致误用宿主机编译器，可以打开这句强制：
# set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
```

![image-20260429165324954](./pic/image-20260429165324954.png)



```sh
cd /root/pegasus/vendor/opensource/x265_3.5

mkdir build-aarch64 && cd build-aarch64

cmake ../source \
  -G "Unix Makefiles" \
  -DCMAKE_TOOLCHAIN_FILE=../build/aarch64-linux/crosscompile.cmake \
  -DCMAKE_INSTALL_PREFIX=/root/pegasus/vendor/opensource/x265_3.5/install \
  -DENABLE_SHARED=ON \
  -DENABLE_PIC=ON \
  -DENABLE_ASSEMBLY=OFF \
  -Wno-dev

make -j"$(nproc)" && make install
```

![image-20260429165401463](./pic/image-20260429165401463.png)

![image-20260429165426965](./pic/image-20260429165426965.png)



* 编译完成后，会在install目录下生成如下文件

![image-20260429165455413](./pic/image-20260429165455413.png)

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
# 1. 设置工具链路径
export TOOLCHAIN_BIN="/root/openeuler_gcc_arm64le/bin"
export CROSS_PREFIX="aarch64-openeuler-linux-gnu"
export SYSROOT="$(${TOOLCHAIN_BIN}/${CROSS_PREFIX}-gcc --print-sysroot 2>/dev/null || true)"
SYSROOT="${SYSROOT:-/root/openeuler_gcc_arm64le/aarch64-openeuler-linux-gnu/sysroot}"

export CC="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-gcc"
export CXX="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-g++"
export AR="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-ar"
export LD="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-ld"
export RANLIB="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-ranlib"
export STRIP="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-strip"

# 2. 设置依赖库路径 (请确保这些路径下的 lib 目录中存在 .so 或 .a 文件)
export X264_LIB="/root/pegasus/vendor/opensource/x264/install"
export X265_LIB="/root/pegasus/vendor/opensource/x265_3.5/install"
export V4L2_LIB="/root/pegasus/vendor/opensource/v4l-utils/install"

# 3. 导出 PKG_CONFIG_PATH
export PKG_CONFIG_PATH="${X264_LIB}/lib/pkgconfig:${X265_LIB}/lib/pkgconfig:${V4L2_LIB}/lib/pkgconfig:$PKG_CONFIG_PATH"

# 4. 导出 CFLAGS 和 LDFLAGS
export CFLAGS="-I${X264_LIB}/include -I${X265_LIB}/include -I${V4L2_LIB}/include --sysroot=${SYSROOT}"
export LDFLAGS="-L${X264_LIB}/lib -L${X265_LIB}/lib -L${V4L2_LIB}/lib --sysroot=${SYSROOT}"
```

### 步骤3：修改相关编译脚本

* 在pegasus/platform/ss928v100_gcc/smp/a55_linux/mpp/sample/common/Makefile的第4行，添加一个fPIC选项到CFLAGS，如下图所示：

![image-20251022142837408](pic/image-20251022142837408.png)

* 然后进入到pegasus/platform/ss928v100_gcc/smp/a55_linux/mpp/sample/common目录下，执行 make clean && make 命令，重新生成.o文件
* 注意：请根据自己服务器的实际情况修改里面的绝对路径

```sh
cd /root/pegasus/platform/ss928v100_gcc/smp/a55_linux/mpp/sample/common
make clean && make
```

![image-20260429165603344](./pic/image-20260429165603344.png)

* 在ffmpeg目录下创建一个build_ffmpeg.sh脚本，把下面的内容复制进去

* 注意：请根据自己服务器的实际情况修改里面的绝对路径

![image-20251022150910879](pic/image-20251022150910879.png)

```sh
#!/usr/bin/env bash
set -euo pipefail

#############################################
# FFmpeg 交叉编译脚本（按 docs/gcc/ffmpeg/README.md 整理）
# - 生成 ./hisi_sdk_lib/libhisi_sdk_init.so
# - 配置并运行 FFmpeg ./configure
#
# 说明：
# - 你可以通过环境变量覆盖下面的路径（例如：X265_PATH=... ./build_ffmpeg.sh）
# - 本脚本会自动检测 pkg-config 是否能找到 x265；找不到则自动禁用 --enable-libx265
#############################################

msg() { printf '%s\n' "$*"; }
die() { printf 'ERROR: %s\n' "$*" >&2; exit 1; }

VERBOSE="${VERBOSE:-0}" # 默认 0：减少输出；设为 1 显示详细信息

vmsg() {
  [[ "${VERBOSE}" == "1" ]] && msg "$@"
}

warn() {
  # 统一 WARNING 输出，便于后续做收敛
  msg "WARNING: $*"
}

require_cmd() {
  command -v "$1" >/dev/null 2>&1 || die "找不到命令：$1"
}

pkg_has() {
  local name="$1"
  pkg-config --exists "$name" >/dev/null 2>&1
}

pkg_cflags() {
  local name="$1"
  pkg-config --cflags "$name" 2>/dev/null || true
}

pkg_libs() {
  local name="$1"
  pkg-config --libs "$name" 2>/dev/null || true
}

can_link_x265() {
  # 返回 0 表示“真的能用 x265 编译+链接”
  # 这比单纯 pkg-config --exists 更可信，能覆盖：
  # - x265.pc 存在但路径错
  # - 只装了 pc 没装库/头文件
  # - pc 输出的 -L/-l 组合无法在交叉编译 sysroot 下链接
  #
  # 注意：x265 本质是 C++ 实现（即便提供 C API 头文件），
  # 仅用 $CC 链接经常会因为缺少 libstdc++ 等依赖而失败；
  # 而 pkg-config 的 --libs 也不一定会把 -lstdc++ 带出来。
  # 所以这里用 $CXX 做最终链接，并补齐常见依赖。
  local tmpd
  tmpd="$(mktemp -d)"
  trap 'rm -rf "$tmpd"' RETURN

  local cflags libs
  cflags="$(pkg_cflags x265)"
  libs="$(pkg_libs x265)"

  if [[ -z "$cflags" || -z "$libs" ]]; then
    return 1
  fi

  cat >"${tmpd}/conftest.cpp" <<'EOF'
#include <x265.h>
int main(void) {
  x265_param p;
  x265_param_default(&p);
  return 0;
}
EOF

  # 注意：这里要用交叉编译器做真正的链接测试
  # 额外补齐常见的 C++ 运行库依赖（避免误判）。
  if ! "$CXX" --sysroot="${SYSROOT}" -o "${tmpd}/conftest" "${tmpd}/conftest.cpp" ${cflags} ${libs} -lstdc++ -lm -lpthread -ldl >/dev/null 2>&1; then
    return 1
  fi

  return 0
}

add_pkg_dir_if_exists() {
  local d="$1"
  [[ -d "$d" ]] || return 0
  if [[ -z "${_PKG_DIRS:-}" ]]; then
    _PKG_DIRS="$d"
  else
    _PKG_DIRS="${_PKG_DIRS}:$d"
  fi
}

setup_pkg_config_env() {
  # 交叉编译时，尽量避免 pkg-config 混入宿主机默认路径。
  #
  # 重要：PKG_CONFIG_SYSROOT_DIR 的行为是“把 .pc 里的前缀路径整体加上 sysroot”。
  # 如果你的三方库（x264/x265/v4l2）安装在 sysroot 外（例如 /root/pegasus/vendor/opensource/...），
  # 那么启用 PKG_CONFIG_SYSROOT_DIR 会把路径变成：
  #   ${SYSROOT}/root/pegasus/vendor/opensource/...
  # 从而导致找不到头文件/库，出现“pkg-config 能找到，但链接失败”的情况。
  #
  # 因此这里做一个智能判定：只有当三方库前缀本身就在 SYSROOT 之下时，才启用 PKG_CONFIG_SYSROOT_DIR；
  # 否则默认不设置（用户仍可通过环境变量强制设置）。

  is_under_sysroot() {
    local p="$1"
    [[ -n "${SYSROOT:-}" ]] || return 1
    [[ "$p" == "${SYSROOT%/}/"* ]]
  }

  local want_sysroot=0
  if [[ -n "${PKG_CONFIG_SYSROOT_DIR:-}" ]]; then
    # 用户显式设置就尊重
    want_sysroot=1
  else
    if is_under_sysroot "$X264_PATH" || is_under_sysroot "$X265_PATH" || is_under_sysroot "$V4L2_PATH"; then
      want_sysroot=1
    fi
  fi

  if [[ "$want_sysroot" == "1" ]]; then
    export PKG_CONFIG_SYSROOT_DIR="${PKG_CONFIG_SYSROOT_DIR:-$SYSROOT}"
  else
    unset PKG_CONFIG_SYSROOT_DIR || true
  fi

  _PKG_DIRS=""

  # 常见安装布局：lib/pkgconfig、lib64/pkgconfig、share/pkgconfig
  add_pkg_dir_if_exists "${X264_PATH}/lib/pkgconfig"
  add_pkg_dir_if_exists "${X264_PATH}/lib64/pkgconfig"
  add_pkg_dir_if_exists "${X264_PATH}/share/pkgconfig"

  add_pkg_dir_if_exists "${X265_PATH}/lib/pkgconfig"
  add_pkg_dir_if_exists "${X265_PATH}/lib64/pkgconfig"
  add_pkg_dir_if_exists "${X265_PATH}/share/pkgconfig"

  add_pkg_dir_if_exists "${V4L2_PATH}/lib/pkgconfig"
  add_pkg_dir_if_exists "${V4L2_PATH}/lib64/pkgconfig"
  add_pkg_dir_if_exists "${V4L2_PATH}/share/pkgconfig"

  # 允许外部追加（但不要让它抢占我们的交叉编译路径）
  if [[ -n "${PKG_CONFIG_PATH:-}" ]]; then
    export PKG_CONFIG_PATH="${_PKG_DIRS}:${PKG_CONFIG_PATH}"
  else
    export PKG_CONFIG_PATH="${_PKG_DIRS}"
  fi

  # 覆盖默认搜索目录，避免 /usr/lib/pkgconfig 等宿主路径影响检测
  export PKG_CONFIG_LIBDIR="${_PKG_DIRS}${PKG_CONFIG_LIBDIR:+:${PKG_CONFIG_LIBDIR}}"
}

pc_file_hint() {
  local prefix="$1"
  local name="$2"
  local cands=(
    "${prefix}/lib/pkgconfig/${name}.pc"
    "${prefix}/lib64/pkgconfig/${name}.pc"
    "${prefix}/share/pkgconfig/${name}.pc"
  )
  local c
  for c in "${cands[@]}"; do
    if [[ -f "$c" ]]; then
      printf '%s' "$c"
      return 0
    fi
  done
  # fallback：返回最常见的那个
  printf '%s' "${cands[0]}"
  return 0
}

abspath() {
  local p="$1"
  if [[ "$p" == /* ]]; then
    printf '%s' "$p"
  else
    printf '%s/%s' "$(pwd)" "$p"
  fi
}

# --- 1) 路径配置（可通过环境变量覆盖） ---
TOOLCHAIN_BIN="${TOOLCHAIN_BIN:-/root/openeuler_gcc_arm64le/bin}"
CROSS_PREFIX="${CROSS_PREFIX:-aarch64-openeuler-linux-gnu}"
SYSROOT="${SYSROOT:-$("${TOOLCHAIN_BIN}/${CROSS_PREFIX}-gcc" --print-sysroot 2>/dev/null || true)}"
SYSROOT="${SYSROOT:-/root/openeuler_gcc_arm64le/aarch64-openeuler-linux-gnu/sysroot}"

HISI_SDK_BASE="${HISI_SDK_BASE:-/root/pegasus/platform/ss928v100_gcc/smp/a55_linux}"
HISI_MPP_BASE="${HISI_MPP_BASE:-${HISI_SDK_BASE}/mpp}"
HISI_COMMON_DIR="${HISI_COMMON_DIR:-${HISI_SDK_BASE}/mpp/sample/common}"

X264_PATH="${X264_PATH:-/root/pegasus/vendor/opensource/x264/install}"
X265_PATH="${X265_PATH:-/root/pegasus/vendor/opensource/x265_3.5/install}"
V4L2_PATH="${V4L2_PATH:-/root/pegasus/vendor/opensource/v4l-utils/install}"

FF_PREFIX="${FF_PREFIX:-$(abspath ./install)}"
SDK_LIB_DIR="${SDK_LIB_DIR:-$(abspath ./hisi_sdk_lib)}"

# --- 2) 工具链变量 ---
export CC="${CC:-${TOOLCHAIN_BIN}/${CROSS_PREFIX}-gcc}"
export CXX="${CXX:-${TOOLCHAIN_BIN}/${CROSS_PREFIX}-g++}"
export AR="${AR:-${TOOLCHAIN_BIN}/${CROSS_PREFIX}-ar}"
export STRIP="${STRIP:-${TOOLCHAIN_BIN}/${CROSS_PREFIX}-strip}"

require_cmd "$CC"
require_cmd "$CXX"
require_cmd "$AR"
require_cmd "$STRIP"
require_cmd pkg-config

mkdir -p "$SDK_LIB_DIR"

# --- 3) 构建 Hisi SDK 辅助库 ---
LINK_LIBS="-lss_mpi -lot_osal -lot_irq -lot_sys -lsecurec -lpthread -lm -lstdc++ -ldl -lrt"

msg ">>> 正在构建 libhisi_sdk_init.so ..."
"$CC" -shared -fPIC --sysroot="${SYSROOT}" \
  -o "${SDK_LIB_DIR}/libhisi_sdk_init.so" \
  "${HISI_COMMON_DIR}/sdk_init.o" "${HISI_COMMON_DIR}/sdk_exit.o" \
  -L"${HISI_MPP_BASE}/out/lib" \
  ${LINK_LIBS} \
  -Wl,--allow-shlib-undefined

msg "✓ libhisi_sdk_init.so 创建成功"

# --- 4) pkg-config / include / lib 路径 ---
setup_pkg_config_env
EXTRA_CFLAGS="-fPIC -I${HISI_COMMON_DIR} -I${HISI_MPP_BASE}/include -I${HISI_SDK_BASE}/mpp/out/include --sysroot=${SYSROOT}"

# 运行时依赖库白名单（参考 OpenHarmony/clang README 的 allowlist 思路）
# 背景：
# - 海思/MPP 的部分 .so 可能 DT_NEEDED 不完整，导致运行时出现：
#   - /usr/lib64/libss_mpi.so: undefined symbol: voice_decode_frame
#   - /usr/lib64/libot_sys.so: undefined symbol: cmpi_stop_modules
# - 解决思路：让最终 ffmpeg 可执行文件显式依赖一组“可能提供符号/初始化模块”的库，
#   并通过 --no-as-needed 强制写入 DT_NEEDED。
#
# 可通过环境变量覆盖（建议按需裁剪，先全量保证能跑）：
#   HISI_RUNTIME_LIBS="-lot_sys -lot_osal -lss_mpi ..."
#
# 默认：尽量对齐 OpenHarmony 脚本 allowlist（偏全量，便于先跑通）
HISI_RUNTIME_LIBS_DEFAULT=(
  -lsecurec
  -lot_base
  -lot_osal
  -lot_sys
  -lot_chnl
  -lot_rgn
  -lot_gdc
  -lot_vgs
  -lot_dis
  -lot_vpp
  -lot_vi
  -lot_isp
  -lot_vpss
  -lot_vo
  -lot_vedu
  -lot_rc
  -lot_venc
  -lot_h264e
  -lot_h265e
  -lot_jpege
  -lot_jpegd
  -lot_vfmw
  -lot_vdec
  -lot_irq
  -lot_mpi_isp
  -lss_ive
  -lss_dpu_rect
  -lss_dpu_match
  -lss_mau
  -lsvp_acl
  -lot_aio
  -lot_ai
  -lot_ao
  -lot_aenc
  -lot_adec
  -lot_acodec
  -lot_pwm
  -lot_piris
  -lss_mpi
  -lss_hdmi
  -lss_isp
  -lss_ae
  -lss_awb
  -lss_voice_engine
  -lss_calcflicker
  -lot_sensor_i2c
  -lss_extend_stats
  -lss_ir_auto
  -lss_bnr
  -lss_acs
  -lss_drc
  -lss_dehaze
  -lss_ldci
  -lss_crb
  -lprotobuf-c
  -lss_upvqe
  -lss_dnvqe
)

# 关键：libss_mpi.so 未在 DT_NEEDED 中声明 libss_voice_engine，但依赖 voice_decode_frame；
# 该符号由 libss_voice_engine.so 提供，必须进入最终 ffmpeg 的 NEEDED，否则板端 symbol lookup 失败。
HISI_RUNTIME_LIBS_ESSENTIAL=(
  -lss_voice_engine
)

library_exists_in_dirs() {
  # $1: libname without "lib" prefix, e.g. "ot_sys" for -lot_sys
  local name="${1:-}"
  shift || true
  [[ -n "$name" ]] || return 1
  local d
  for d in "$@"; do
    [[ -d "$d" ]] || continue
    if [[ -f "$d/lib${name}.so" || -f "$d/lib${name}.so.0" || -f "$d/lib${name}.a" ]]; then
      return 0
    fi
    # 兼容带版本号的 so
    if compgen -G "$d/lib${name}.so.*" >/dev/null 2>&1; then
      return 0
    fi
  done
  return 1
}

filter_existing_link_flags() {
  # 输入：一组 "-lxxx" flags
  # 输出：只保留在给定 lib dirs 中能找到的 flags
  local -a in_flags=("$@")
  local -a out_flags=()
  local -a missing_flags=()
  local f name
  for f in "${in_flags[@]}"; do
    if [[ "$f" =~ ^-l(.+)$ ]]; then
      name="${BASH_REMATCH[1]}"
      if library_exists_in_dirs "$name" "${HISI_LIB_DIRS[@]}"; then
        out_flags+=("$f")
      else
        missing_flags+=("$f")
      fi
    else
      out_flags+=("$f")
    fi
  done

  if (( ${#missing_flags[@]} > 0 )); then
    if [[ "${VERBOSE}" == "1" ]]; then
      local mf
      for mf in "${missing_flags[@]}"; do
        warn "跳过不存在的库依赖：${mf}（在 ${HISI_LIB_DIRS[*]} 未找到对应的 lib*.so/.a）"
      done
    else
      warn "有 ${#missing_flags[@]} 个 allowlist 库在 out/lib 中不存在，已自动跳过（如需列表：VERBOSE=1）"
    fi
  fi
  printf '%s ' "${out_flags[@]}"
}

if [[ -n "${HISI_RUNTIME_LIBS:-}" ]]; then
  # shellcheck disable=SC2206
  HISI_RUNTIME_LIBS_ARR=( ${HISI_RUNTIME_LIBS} )
else
  HISI_RUNTIME_LIBS_ARR=( "${HISI_RUNTIME_LIBS_DEFAULT[@]}" )
fi

# Hisilicon/MPP 库目录（用于过滤 allowlist，避免 configure 链接测试直接失败）
HISI_LIB_DIRS=(
  "${HISI_MPP_BASE}/out/lib"
  "${HISI_MPP_BASE}/out/lib/svp_npu"
  "${SDK_LIB_DIR}"
)

# 必需库优先加入再过滤；若 SDK 中缺失则立刻失败，避免静默跳过导致 DT_NEEDED 不完整
for _ess in "${HISI_RUNTIME_LIBS_ESSENTIAL[@]}"; do
  if [[ "$_ess" =~ ^-l(.+)$ ]]; then
    _n="${BASH_REMATCH[1]}"
    if ! library_exists_in_dirs "$_n" "${HISI_LIB_DIRS[@]}"; then
      die "缺少必需运行库：lib${_n}.so（${_ess}），无法链接 voice_decode_frame 等符号。请检查 HISI_MPP_BASE=${HISI_MPP_BASE}"
    fi
  fi
done

# rpath：优先使用安装目录相对路径，其次允许你覆盖为板端系统目录
# 默认增加 svp_npu（OpenHarmony README 也会把它加入 LD_LIBRARY_PATH）
TARGET_RPATH_DIR="${TARGET_RPATH_DIR:-\$ORIGIN/../lib}"
TARGET_RPATH_NPU_DIR="${TARGET_RPATH_NPU_DIR:-\$ORIGIN/../lib/svp_npu}"
RPATH_FLAGS=(
  "-Wl,-rpath,${TARGET_RPATH_DIR}"
  "-Wl,-rpath,${TARGET_RPATH_NPU_DIR}"
  "-Wl,--enable-new-dtags"
)

# 合并 essential + 用户/默认列表后再过滤（essential 已校验存在）
HISI_RUNTIME_LIBS_MERGED=( "${HISI_RUNTIME_LIBS_ESSENTIAL[@]}" "${HISI_RUNTIME_LIBS_ARR[@]}" )
HISI_RUNTIME_LIBS_FILTERED="$(filter_existing_link_flags "${HISI_RUNTIME_LIBS_MERGED[@]}")"

if [[ -z "${HISI_RUNTIME_LIBS_FILTERED// /}" ]]; then
  die "HISI_RUNTIME_LIBS_FILTERED 为空（运行库 allowlist 全部被跳过）。请检查 HISI_MPP_BASE/out/lib 是否齐全。"
fi

EXTRA_LDFLAGS="-fPIC -L${SDK_LIB_DIR} -L${HISI_MPP_BASE}/out/lib -lhisi_sdk_init \
  -L${HISI_MPP_BASE}/out/lib/svp_npu \
  -Wl,--no-as-needed ${HISI_RUNTIME_LIBS_FILTERED} -Wl,--as-needed \
  ${RPATH_FLAGS[*]} \
  ${LINK_LIBS}"

# --- 5) 自动处理 x265 not found using pkg-config ---
ENABLE_X265=1
if ! pkg_has x265; then
  ENABLE_X265=0
  msg "========================================"
  msg "WARNING: pkg-config 找不到 x265，将自动禁用 --enable-libx265"
  msg "- 期望的 .pc 路径：$(pc_file_hint "${X265_PATH}" x265)"
  msg "- 当前 PKG_CONFIG_PATH：${PKG_CONFIG_PATH:-}"
  msg "- 当前 PKG_CONFIG_LIBDIR：${PKG_CONFIG_LIBDIR:-}"
  msg "- 当前 PKG_CONFIG_SYSROOT_DIR：${PKG_CONFIG_SYSROOT_DIR:-}"
  msg "- 调试命令：pkg-config --print-errors --cflags --libs x265"
  msg "如果你确认 x265 已安装，请检查 X265_PATH 是否指向正确 install 目录。"
  msg "========================================"
else
  # pkg-config 能找到不代表能链接，额外做一次真实的编译/链接探测
  if ! can_link_x265; then
    ENABLE_X265=0
    msg "========================================"
    msg "WARNING: pkg-config 能找到 x265，但交叉编译器无法用其输出完成链接，将自动禁用 --enable-libx265"
    msg "- x265.pc：$(pc_file_hint "${X265_PATH}" x265)"
    msg "- pkg-config --cflags x265：$(pkg_cflags x265)"
    msg "- pkg-config --libs   x265：$(pkg_libs x265)"
    msg "- 建议你在服务器手动跑："
    msg "  pkg-config --print-errors --cflags --libs x265"
    msg "  并确认对应的 lib 目录下确实有 libx265.so / libx265.a"
    msg "========================================"
  fi
fi

# x264 / v4l2 也做一下快速提示（缺了通常也会 configure 失败）
if ! pkg_has x264; then
  msg "WARNING: pkg-config 找不到 x264（后续可能 configure 失败）。期望：$(pc_file_hint "${X264_PATH}" x264)"
fi
if ! pkg_has libv4l2; then
  msg "WARNING: pkg-config 找不到 libv4l2（后续可能 configure 失败）。期望：$(pc_file_hint "${V4L2_PATH}" libv4l2)"
fi

# --- 6) 准备 FFmpeg 编译参数 ---
CONFIGURE_ARGS=(
  --prefix="${FF_PREFIX}"
  --arch=aarch64
  --target-os=linux
  --enable-cross-compile
  --cc="${CC}"
  --cxx="${CXX}"
  --ar="${AR}"
  --strip="${STRIP}"
  --sysroot="${SYSROOT}"
  --pkg-config="pkg-config"
  --enable-gpl
  --enable-libx264
  --enable-libv4l2
  --enable-encoder=h264_ss928,h265_ss928,mjpeg_ss928
  --enable-decoder=h264_ss928,h265_ss928,mjpeg_ss928
  --extra-cflags="${EXTRA_CFLAGS}"
  --extra-ldflags="${EXTRA_LDFLAGS}"
  --extra-ldexeflags="-Wl,--allow-shlib-undefined -Wl,--no-as-needed ${HISI_RUNTIME_LIBS_FILTERED} -Wl,--as-needed ${RPATH_FLAGS[*]}"
  --disable-static
  --enable-shared
)

if [[ "${ENABLE_X265}" == "1" ]]; then
  CONFIGURE_ARGS+=( --enable-libx265 )
fi

msg "========================================"
msg "开始配置 FFmpeg..."
msg "========================================"

print_config_log_tail() {
  local log="ffbuild/config.log"
  [[ -f "$log" ]] || return 0
  msg ""
  msg "-------- ffbuild/config.log (last 120 lines) --------"
  if command -v tail >/dev/null 2>&1; then
    tail -n 120 "$log" 2>/dev/null || true
  else
    # fallback
    sed -n '1h;1!H;${g;s/.*\\(\n.*\\)\\{120\\}/\\1/;p;}' "$log" 2>/dev/null || true
  fi
  msg "-----------------------------------------------------"
}

print_compiler_test_errors() {
  # 从 config.log 中尽量抽取“编译器自测失败”的真实报错行
  local log="ffbuild/config.log"
  [[ -f "$log" ]] || return 0
  msg ""
  msg "-------- compiler test related errors (grep) --------"
  # 只抓高信号关键字，避免刷屏
  grep -nE "unable to create an executable file|C compiler test failed|collect2:|ld(\.bfd)?:|skipping incompatible|cannot find|crt1\.o|crti\.o|crtn\.o|libgcc|libc\.so" "$log" 2>/dev/null | tail -n 120 || true
  msg "-----------------------------------------------------"
}

run_configure() {
  # 默认把 configure 输出收敛到日志文件，避免刷屏；失败时再摘出来
  local log="${CONFIGURE_LOG:-./ffbuild_configure.log}"
  if [[ "${VERBOSE}" == "1" ]]; then
    vmsg "configure 命令：./configure $*"
    ./configure "$@" || return 1
  else
    ./configure "$@" >"$log" 2>&1 || return 1
  fi
  return 0
}

# 重要策略（已被你的日志验证）：
# - 带一大串 HISI_RUNTIME_LIBS/--no-as-needed/rpath 的链接参数会让 configure 的“编译器自测”失败
# - 但这些库又确实是板端运行时解 undefined symbol 必需的
# 因此：
#   1) configure 阶段使用最小 ldflags 通过自测
#   2) configure 成功后，再把 runtime libs / rpath 注入 ffbuild/config.mak（影响最终可执行文件链接）
CONFIGURE_ARGS_MIN=(
  --prefix="${FF_PREFIX}"
  --arch=aarch64
  --target-os=linux
  --enable-cross-compile
  --cc="${CC}"
  --cxx="${CXX}"
  --ar="${AR}"
  --strip="${STRIP}"
  --sysroot="${SYSROOT}"
  --pkg-config="pkg-config"
  --enable-gpl
  --enable-libx264
  --enable-libv4l2
  --enable-encoder=h264_ss928,h265_ss928,mjpeg_ss928
  --enable-decoder=h264_ss928,h265_ss928,mjpeg_ss928
  --extra-cflags="${EXTRA_CFLAGS}"
  # configure 阶段：只保留最基础的 ldflags（避免 allowlist/rpath 影响编译器自测）
  --extra-ldflags="-fPIC -L${SDK_LIB_DIR} -L${HISI_MPP_BASE}/out/lib -L${HISI_MPP_BASE}/out/lib/svp_npu -lhisi_sdk_init ${LINK_LIBS}"
  --extra-ldexeflags="-Wl,--allow-shlib-undefined"
  --disable-static
  --enable-shared
)
if [[ "${ENABLE_X265}" == "1" ]]; then
  CONFIGURE_ARGS_MIN+=( --enable-libx265 )
fi

if ! run_configure "${CONFIGURE_ARGS_MIN[@]}"; then
  msg ""
  msg "❌ 配置失败。"
  if [[ "${VERBOSE}" != "1" ]]; then
    msg "提示：已将 configure 输出写入 ${CONFIGURE_LOG:-./ffbuild_configure.log}"
  fi
  msg "下面打印 config.log 末尾以便定位："
  print_config_log_tail
  print_compiler_test_errors

  exit 1
fi

msg ""
msg "✅ 配置成功！将替换 ffbuild/config.mak 中的 LDEXEFLAGS（避免板端 undefined symbol）"

patch_ffbuild_ldexeflags_line() {
  # 旧实现使用文件末尾 LDEXEFLAGS+=，曾出现未参与最终链接的情况；改为直接改写唯一的
  # “LDEXEFLAGS= ...” 行，确保 ffmpeg/ffprobe 等可执行文件链接参数完整。
  local mk="ffbuild/config.mak"
  [[ -f "$mk" ]] || die "找不到 ${mk}（configure 未成功生成）"

  # 删除旧版本脚本追加在文件末尾的注释 + LDEXEFLAGS+= 块（若存在）
  if grep -q '^# HISI_RUNTIME_LIBS_INJECTED=1$' "$mk" 2>/dev/null; then
    awk '
      /^# HISI_RUNTIME_LIBS_INJECTED=1$/ { skip = 1; next }
      skip && /^LDEXEFLAGS\+=/ { skip = 0; next }
      skip { next }
      { print }
    ' "$mk" >"${mk}.strip" && mv "${mk}.strip" "$mk"
  fi

  local rf rf_make rpath_tail=""
  for rf in "${RPATH_FLAGS[@]}"; do
    rf_make="$(printf '%s' "$rf" | sed 's/\$/$$/g')"
    rpath_tail+=" ${rf_make}"
  done

  local new_line
  new_line="LDEXEFLAGS= -Wl,--allow-shlib-undefined -Wl,--no-as-needed ${HISI_RUNTIME_LIBS_FILTERED} -Wl,--as-needed${rpath_tail}"

  local replaced=0
  while IFS= read -r line || [[ -n "$line" ]]; do
    if [[ "$line" == LDEXEFLAGS=* ]]; then
      printf '%s\n' "$new_line"
      replaced=1
      continue
    fi
    printf '%s\n' "$line"
  done <"$mk" >"${mk}.new"

  if [[ "$replaced" != 1 ]]; then
    rm -f "${mk}.new"
    die "未在 ${mk} 中找到 LDEXEFLAGS= 行（可能 configure 输出格式变化），无法写入 Hisi 运行库链接参数"
  fi
  mv "${mk}.new" "$mk"

  msg "✓ 已替换 ${mk} 中的 LDEXEFLAGS（含 -lss_voice_engine 等，用于补齐 libss_mpi 未声明的 DT_NEEDED）"
  vmsg ">>> 新 LDEXEFLAGS 预览（截断显示）：${new_line:0:220}..."
}

patch_ffbuild_ldexeflags_line

msg "接下来请重新完整链接：make clean && make -j\$(nproc) && make install"
msg "（若仅增量 make，可能仍使用旧的 ffmpeg 链接结果；至少执行：rm -f ffmpeg_g fftools/ffmpeg_g && make -j\$(nproc)）"
```

### 步骤4：编译ffmpeg

* 在服务器的命令行，执行下面的命令，进行编译ffmpeg前的配置

```sh
chmod +x build_ffmpeg.sh

./build_ffmpeg.sh
```

![image-20260429165631483](./pic/image-20260429165631483.png)

* 在服务器的命令行，执行下面的命令，进行ffmpeg的编译

```sh
make -j$(nproc) && make install
```

![image-20260429165648074](./pic/image-20260429165648074.png)

* 编译完成之后，会在install目录下生成下面的内容
* 并且在ffmpeg目录下生成一个hisi_sdk_lib的文件夹，里面有一个libhisi_sdk_init.so库

![image-20260429165656879](./pic/image-20260429165656879.png)

![image-20251022151540301](pic/image-20251022151540301.png)

### 步骤5：编译sample

* 在服务器的命令行，执行下面的命令，分别编译ffmpeg和hisi目录下的编解码案例

```sh
cd sample/ffmpeg
```

将Makefile替换成下面的（注意路径替换正确）

~~~bash
# 1. 根目录改为你的真实用户目录
ROOT_DIR := /root

# 2. 编译器改为 GCC（利用你配置好的 PATH 环境变量）
CXX := aarch64-openeuler-linux-gnu-g++

# 3. 头文件路径（指向 GCC 版本的 SDK）
INCLUDES := \
  -I${ROOT_DIR}/pegasus/vendor/opensource/ffmpeg/install/include \
  -I${ROOT_DIR}/pegasus/platform/ss928v100_gcc/smp/a55_linux/mpp/out/include \
  -I${ROOT_DIR}/pegasus/platform/ss928v100_gcc/smp/a55_linux/mpp/sample/common

# 4. 库路径（指向 GCC 版本的库）
LIB_PATHS := \
  -L${ROOT_DIR}/pegasus/vendor/opensource/ffmpeg/hisi_sdk_lib \
  -L${ROOT_DIR}/pegasus/vendor/opensource/ffmpeg/install/lib \
  -L${ROOT_DIR}/pegasus/platform/ss928v100_gcc/smp/a55_linux/mpp/out/lib \
  -L${ROOT_DIR}/pegasus/platform/ss928v100_gcc/smp/a55_linux/mpp/out/lib/svp_npu \
  -L${ROOT_DIR}/pegasus/vendor/opensource/x264/install/lib

# 5. 链接选项（与海思 build_ffmpeg.sh 中 HISI_RUNTIME_LIBS_DEFAULT 对齐；须整块放在 --no-as-needed 内写入 DT_NEEDED）
LDFLAGS := \
  -Wl,-rpath,${ROOT_DIR}/pegasus/vendor/opensource/ffmpeg/install/lib \
  -Wl,--allow-shlib-undefined \
  -Wl,--no-as-needed \
  -lhisi_sdk_init \
  -lsecurec \
  -lot_base \
  -lot_osal \
  -lot_sys \
  -lot_chnl \
  -lot_rgn \
  -lot_gdc \
  -lot_vgs \
  -lot_dis \
  -lot_vpp \
  -lot_vi \
  -lot_isp \
  -lot_vpss \
  -lot_vo \
  -lot_vedu \
  -lot_rc \
  -lot_venc \
  -lot_h264e \
  -lot_h265e \
  -lot_jpege \
  -lot_jpegd \
  -lot_vfmw \
  -lot_vdec \
  -lot_irq \
  -lot_mpi_isp \
  -lss_ive \
  -lss_dpu_rect \
  -lss_dpu_match \
  -lss_mau \
  -lsvp_acl \
  -lot_aio \
  -lot_ai \
  -lot_ao \
  -lot_aenc \
  -lot_adec \
  -lot_acodec \
  -lot_pwm \
  -lot_piris \
  -lss_mpi \
  -lss_hdmi \
  -lss_isp \
  -lss_ae \
  -lss_awb \
  -lss_voice_engine \
  -lss_calcflicker \
  -lot_sensor_i2c \
  -lss_extend_stats \
  -lss_ir_auto \
  -lss_bnr \
  -lss_acs \
  -lss_drc \
  -lss_dehaze \
  -lss_ldci \
  -lss_crb \
  -lprotobuf-c \
  -lss_upvqe \
  -lss_dnvqe \
  -Wl,--as-needed \
  -lavdevice -lavformat -lavfilter -lavcodec -lswresample -lswscale -lavutil \
  -lpostproc -lx264 \
  -lpthread -lm -lstdc++ -ldl -lrt

# 源文件列表
SRCS := 264dec.cpp 264enc.cpp 265dec.cpp 265enc.cpp mjpegdec.cpp mjpegenc.cpp

# 输出目录
OUT_DIR := $(CURDIR)/out
TARGET_NAMES := $(SRCS:.cpp=)
TARGETS := $(addprefix $(OUT_DIR)/,$(TARGET_NAMES))

# 默认目标
all: $(TARGETS)

# 编译规则
$(OUT_DIR)/%: %.cpp
	@mkdir -p $(OUT_DIR)
	$(CXX) -o $@ $< $(INCLUDES) $(LIB_PATHS) $(LDFLAGS)
	@echo "✅ 编译完成: $@"

# 清理目标
clean:
	rm -f $(TARGETS)
	@echo "🧹 已清理生成文件"
~~~

~~~bash
make
~~~

![image-20251022155422517](./pic/image-20260429165747560.png)

编译完成后out目录下生成可执行文件

![image-20260429165811417](./pic/image-20260429165811417.png)

2.编译hisi案例：

将hisi目录下的Makefile替换成以下的（注意路径替换）

~~~bash
# 1. 根目录改为你的真实用户目录
ROOT_DIR := /root

# 2. 编译器改为 GCC（利用你配置好的 PATH 环境变量）
CXX := aarch64-openeuler-linux-gnu-g++

# 3. 头文件路径（指向 GCC 版本的 SDK）
INCLUDES := \
  -I${ROOT_DIR}/pegasus/vendor/opensource/ffmpeg/install/include \
  -I${ROOT_DIR}/pegasus/platform/ss928v100_gcc/smp/a55_linux/mpp/out/include \
  -I${ROOT_DIR}/pegasus/platform/ss928v100_gcc/smp/a55_linux/mpp/sample/common

# 4. 库路径（指向 GCC 版本的库）
LIB_PATHS := \
  -L${ROOT_DIR}/pegasus/vendor/opensource/ffmpeg/hisi_sdk_lib \
  -L${ROOT_DIR}/pegasus/vendor/opensource/ffmpeg/install/lib \
  -L${ROOT_DIR}/pegasus/platform/ss928v100_gcc/smp/a55_linux/mpp/out/lib \
  -L${ROOT_DIR}/pegasus/platform/ss928v100_gcc/smp/a55_linux/mpp/out/lib/svp_npu \
  -L${ROOT_DIR}/pegasus/vendor/opensource/x264/install/lib

# 5. 链接选项（与海思 build_ffmpeg.sh 中 HISI_RUNTIME_LIBS_DEFAULT 对齐；须整块放在 --no-as-needed 内写入 DT_NEEDED）
LDFLAGS := \
  -Wl,-rpath,${ROOT_DIR}/pegasus/vendor/opensource/ffmpeg/install/lib \
  -Wl,--allow-shlib-undefined \
  -Wl,--no-as-needed \
  -lhisi_sdk_init \
  -lsecurec \
  -lot_base \
  -lot_osal \
  -lot_sys \
  -lot_chnl \
  -lot_rgn \
  -lot_gdc \
  -lot_vgs \
  -lot_dis \
  -lot_vpp \
  -lot_vi \
  -lot_isp \
  -lot_vpss \
  -lot_vo \
  -lot_vedu \
  -lot_rc \
  -lot_venc \
  -lot_h264e \
  -lot_h265e \
  -lot_jpege \
  -lot_jpegd \
  -lot_vfmw \
  -lot_vdec \
  -lot_irq \
  -lot_mpi_isp \
  -lss_ive \
  -lss_dpu_rect \
  -lss_dpu_match \
  -lss_mau \
  -lsvp_acl \
  -lot_aio \
  -lot_ai \
  -lot_ao \
  -lot_aenc \
  -lot_adec \
  -lot_acodec \
  -lot_pwm \
  -lot_piris \
  -lss_mpi \
  -lss_hdmi \
  -lss_isp \
  -lss_ae \
  -lss_awb \
  -lss_voice_engine \
  -lss_calcflicker \
  -lot_sensor_i2c \
  -lss_extend_stats \
  -lss_ir_auto \
  -lss_bnr \
  -lss_acs \
  -lss_drc \
  -lss_dehaze \
  -lss_ldci \
  -lss_crb \
  -lprotobuf-c \
  -lss_upvqe \
  -lss_dnvqe \
  -Wl,--as-needed \
  -lavdevice -lavformat -lavfilter -lavcodec -lswresample -lswscale -lavutil \
  -lpostproc -lx264 \
  -lpthread -lm -lstdc++ -ldl -lrt

# 源文件列表
SRCS := hisi_264vdec.cpp hisi_264venc.cpp  hisi_265vdec.cpp hisi_265venc.cpp hisi_mjpegvdec.cpp hisi_mjpegvenc.cpp

# 输出目录
OUT_DIR := $(CURDIR)/out
TARGET_NAMES := $(SRCS:.cpp=)
TARGETS := $(addprefix $(OUT_DIR)/,$(TARGET_NAMES))

# 默认目标
all: $(TARGETS)

# 编译规则
$(OUT_DIR)/%: %.cpp
	@mkdir -p $(OUT_DIR)
	$(CXX) -o $@ $< $(INCLUDES) $(LIB_PATHS) $(LDFLAGS)
	@echo "✅ 编译完成: $@"

# 清理目标
clean:
	rm -f $(TARGETS)
	@echo "🧹 已清理生成文件"

~~~

~~~bash
make
~~~

out目录下会生成可执行文件

![image-20260429165848869](./pic/image-20260429165848869.png)

## 4、板端验证

### 步骤1：配置板端环境

* 1、确保开发板已经烧录目标系统（openEuler / 业务系统镜像等）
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
export PATH=/root/zsks/ffmpeg_install/bin:$PATH
export LD_LIBRARY_PATH=/root/zsks/libv4l2_install/lib:$LD_LIBRARY_PATH
export LD_LIBRARY_PATH=/root/zsks/x264_install/lib:$LD_LIBRARY_PATH
export LD_LIBRARY_PATH=/root/zsks/x265_install/lib:$LD_LIBRARY_PATH
export LD_LIBRARY_PATH=/root/zsks/ffmpeg_install/lib:$LD_LIBRARY_PATH
export LD_LIBRARY_PATH=/root/zsks/lib/lib:$LD_LIBRARY_PATH
export LD_LIBRARY_PATH=/root/zsks/lib/lib:/root/zsks/lib/svp_npu/:$LD_LIBRARY_PATH

export LD_LIBRARY_PATH=/usr/lib64:/usr/lib64/svp_npu:/root/ffmpeg/install/lib:$LD_LIBRARY_PATH
```

![image-20260429171601772](./pic/image-20260429171601772.png)

### 步骤3：测试ffmpeg是否正常工作(有问题)

* 在开发板的命令行，执行下面的命令，获取ffmpeg的版本号

```sh
cd /mnt/ffmpeg/ffmpeg_install/bin/

ffmpeg -version
```

![image-20260429174047698](./pic/image-20260429174047698.png)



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

![image-20260429174602269](./pic/image-20260429174602269.png)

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
