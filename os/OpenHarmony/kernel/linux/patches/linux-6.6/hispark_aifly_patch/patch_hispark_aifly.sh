#!/bin/sh
# Copyright (c) 2026 HiSilicon (Shanghai) Technologies Co., Ltd.
 # This program free software; you can redistribute it and/or
 # modify it under the terms of the GNU General Public License
 # as published by the Free Software Foundation; either version 2
 # of the License, or (at your option) any later version.
 #
 # This program is distributed in the hope that it will be useful,
 # but WITHOUT ANY WARRANTY; without even the implied warranty of
 # MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 # GNU General Public License for more details.
 #
 # You should have received a copy of the GNU General Public License
 # along with this program; if not, see
 # <https://www.gnu.org/licenses/>.

patch_dir=${1}
echo "${patch_dir}: ${1}"
echo "Current directory $(pwd)"
echo "patching aifly begin..."
patch -p1 < ${patch_dir}/0001-kernel-hispark_aifly.patch
patch -p1 < ${patch_dir}/0002-kernel-compile-support.patch
patch -p1 < ${patch_dir}/0003-support-eulerpi-uvc-and-ethernet.patch
patch -p1 < ${patch_dir}/0004-kernel-drm-support.patch
patch -p1 < ${patch_dir}/0004-kernel-drm-driver-support.patch
patch -p1 < ${patch_dir}/0005-kernel-dhcp-support.patch
echo "patching aifly finished..."
