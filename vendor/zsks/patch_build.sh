#!/usr/bin/env bash
set -euo pipefail

# 用法：
#   ./patch_build.sh -h        # 脚本使用说明
#   ./patch_build.sh -clang    # 单独打 ss928v100_clang 补丁
#   ./patch_build.sh -gcc      # 单独打 ss928v100_gcc 补丁
#   ./patch_build.sh -all      # 同时打 ss928v100_clang 和 ss928v100_gcc 补丁
#   ./patch_build.sh           # 同时打 ss928v100_clang 和 ss928v100_gcc 补丁（默认等同 -all）

#################################################################################
# Copyright (c) 2025 Zhongshan Kuangshi Microelectronics Technology Co., Ltd.
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#     http://www.apache.org/licenses/LICENSE-2.0
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#
# Modifications Author: yaohongtao (yht@cust.edu.cn)
#################################################################################

ZSKS_PATH="$(pwd)"
EBAINA_PATH="$(pwd)/../ebaina"
OHOS_PATH="$(pwd)/../../os/OpenHarmony"
UBUNTU_PATH="$(pwd)/../../os/Ubuntu"

# 回退到指定版本，ebaina更新patch后删除
############################################################
PEGASUS_PATH="$(pwd)/../../"
CLANG_SDK_PATH="${PEGASUS_PATH}/platform/ss928v100_clang"
GCC_SDK_PATH="${PEGASUS_PATH}/platform/ss928v100_gcc"
PATCH_ROOT="${ZSKS_PATH}/patch"
CLANG_PATCH_DIR="${PATCH_ROOT}/clang"
GCC_PATCH_DIR="${PATCH_ROOT}/gcc"

############################################################

usage() {
  cat <<'EOF'
用法：
  ./patch_build.sh -h        # 脚本使用说明
  ./patch_build.sh -clang    # 单独打 ss928v100_clang 补丁
  ./patch_build.sh -gcc      # 单独打 ss928v100_gcc 补丁
  ./patch_build.sh -all      # 同时打 ss928v100_clang 和 ss928v100_gcc 补丁
  ./patch_build.sh           # 同时打 ss928v100_clang 和 ss928v100_gcc 补丁（默认等同 -all）
EOF
}

need_dir() {
  local d="$1"
  [ -d "$d" ] || { echo "✗ 目录不存在：$d" >&2; exit 1; }
}

need_file() {
  local f="$1"
  [ -f "$f" ] || { echo "✗ 文件不存在：$f" >&2; exit 1; }
}

apply_common_ohos_files() {
  local src_dir="$1"
  need_dir "$OHOS_PATH"
  need_dir "$src_dir"

  cp -rf "${src_dir}/bootargs"            "${OHOS_PATH}/device/soc/hisilicon/hi3403v100/uboot/"
  cp -rf "${src_dir}/boot_image_4GB.bin"  "${OHOS_PATH}/device/soc/hisilicon/hi3403v100/uboot/"
  cp -rf "${src_dir}/emmc_burn_table.xml" "${OHOS_PATH}/device/soc/hisilicon/hi3403v100/uboot/"
  
  # 删掉下面4行，就可以编译出带桌面版本的openharmony镜像
  cp -rf "${src_dir}/init_linux_openharmony.cfg" "${OHOS_PATH}/vendor/hisilicon/hispark_aifly_linux/init_configs/"
  cp -rf "${src_dir}/S82ohos"                    "${OHOS_PATH}/vendor/hisilicon/hispark_aifly_linux/init_configs/etc/init.d/"
  cp -rf "${src_dir}/config.json"                "${OHOS_PATH}/vendor/hisilicon/hispark_aifly_linux/"
  cp -rf "${src_dir}/BUILD.gn"                   "${OHOS_PATH}/device/soc/hisilicon/hi3403v100/sdk_linux/"
}

copy_gcc_linux_open_source_files() {
  local linux_dir="${GCC_SDK_PATH}/open_source/linux"

  cp -rf "${GCC_PATCH_DIR}/0001-zsks-gcc-linux-6.6.y.patch" "$linux_dir/"
  cp -rf "${GCC_PATCH_DIR}/bootargs"         									"${UBUNTU_PATH}/"
  cp -rf "${GCC_PATCH_DIR}/emmc_burn_table.xml"  									"${UBUNTU_PATH}/"
  cp -rf "${GCC_PATCH_DIR}/SS928V100_LPDDR4x_3733M-4GB_2GBX2-A55_1400M-emmc.xlsm"   "${GCC_SDK_PATH}/osdrv/tools/pc/uboot_tools/"
}

apply_clang_patch() {
  need_dir "$EBAINA_PATH"
  need_dir "$CLANG_SDK_PATH"
  need_dir "$CLANG_PATCH_DIR"
  need_file "${CLANG_PATCH_DIR}/0001-support-USB-Camera-and-mipi-camera.patch"

  ( cd "$EBAINA_PATH" )

  # 解压并拷贝 sensor libs 到 OHOS clang SDK 的 mpp/out/lib
  local clang_patch_dir="${EBAINA_PATH}/patch/ss928v100_clang"
  need_dir "$clang_patch_dir"
  need_file "${clang_patch_dir}/sensor_libs.tar.xz"

  ( cd "$clang_patch_dir" && tar xvf sensor_libs.tar.xz )
  if [ -d "${clang_patch_dir}/sensor_libs" ]; then
    cp -rf "${clang_patch_dir}/sensor_libs/"* "${CLANG_SDK_PATH}/smp/a55_linux/mpp/out/lib/"
    if [ -d "${OHOS_PATH}/device/soc/hisilicon/hi3403v100/sdk_linux/smp/a55_linux/mpp/out/lib" ]; then
      mv -f "${clang_patch_dir}/sensor_libs/"* "${OHOS_PATH}/device/soc/hisilicon/hi3403v100/sdk_linux/smp/a55_linux/mpp/out/lib"
    fi
    rm -rf "${clang_patch_dir}/sensor_libs"
  fi

  apply_common_ohos_files "$CLANG_PATCH_DIR"

  ( cd "$CLANG_SDK_PATH" && patch -p1 < "${CLANG_PATCH_DIR}/0001-support-USB-Camera-and-mipi-camera.patch" )
}

apply_gcc_patch() {
  need_dir "$EBAINA_PATH"
  need_dir "$GCC_SDK_PATH"
  need_dir "$GCC_PATCH_DIR"
  need_file "${GCC_PATCH_DIR}/0001-support-USB-Camera-and-mipi-camera.patch"
  need_file "${GCC_PATCH_DIR}/0002_linux_osdrv_makefile.patch"

  ( cd "$EBAINA_PATH" )

  local gcc_patch_dir="${EBAINA_PATH}/patch/ss928v100_gcc"
  need_dir "$gcc_patch_dir"
  need_file "${gcc_patch_dir}/sensor_libs.tar.xz"

  ( cd "$gcc_patch_dir" && tar xvf sensor_libs.tar.xz )
  if [ -d "${gcc_patch_dir}/sensor_libs" ]; then
    mv -f "${gcc_patch_dir}/sensor_libs/"* "${GCC_SDK_PATH}/smp/a55_linux/mpp/out/lib"
    rm -rf "${gcc_patch_dir}/sensor_libs"
  fi

  copy_gcc_linux_open_source_files
  ( cd "$GCC_SDK_PATH" && patch -p1 < "${GCC_PATCH_DIR}/0001-support-USB-Camera-and-mipi-camera.patch" && patch -p1 < "${GCC_PATCH_DIR}/0002_linux_osdrv_makefile.patch" )
}

main() {
  local mode="${1:-all}"
  case "$mode" in
    -h|--help)
      usage
      exit 0
      ;;
    -clang)
      apply_clang_patch
      ;;
    -gcc)
      apply_gcc_patch
      ;;
    -all|all|"")
      apply_clang_patch
      apply_gcc_patch
      ;;
    *)
      echo "✗ 未知参数：$mode" >&2
      usage
      exit 2
      ;;
  esac

  echo "✓ 完成"
}

main "$@"
