# Patch组件<a name="ZH-CN_TOPIC_0000001078264110"></a>

-   [简介](#section11660541593)
-   [目录](#section21571344112)
-   [补丁说明](#section_patch_desc)
-   [使用说明](#section1393789267)

## 简介<a name="section11660541593"></a>

OpenHarmony的Linux内核基于开源Linux内核LTS **6.6.y** 分支演进，在此基线基础上，回合CVE补丁及OpenHarmony特性，作为OpenHarmony Common Kernel基线。针对不同的芯片，各厂商合入对应的板级驱动补丁，完成对OpenHarmony的基线适配。

Linux社区LTS 6.6.y分支信息请查看[kernel官网](https://git.kernel.org/pub/scm/linux/kernel/git/stable/linux.git/log/?h=linux-6.6.y)。

内核的Patch组成模块，在编译构建流程中，针对具体芯片平台，合入对应的架构驱动代码，进行编译对应的内核镜像。所有补丁来源均遵守GPL-2.0协议。

## 目录<a name="section21571344112"></a>

```
kernel/linux/patches
├── linux-6.6
│   ├── common_patch
│   │   └── hdf.patch                          # linux-6.6 HDF 驱动框架补丁
│   ├── hispark_aifly_patch                    # Hi3403V100 芯片补丁
│   │   ├── 0001-kernel-hispark_aifly.patch    # 芯片基础支持
│   │   ├── 0002-kernel-compile-support.patch  # 编译支持
│   │   ├── 0003-support-eulerpi-uvc-and-ethernet.patch  # UVC 和以太网支持
│   │   ├── 0004-kernel-drm-support.patch      # DRM 显示支持
│   │   ├── 0005-kernel-dhcp-support.patch     # DHCP 支持
│   │   └── patch_hispark_aifly.sh             # 补丁应用脚本
│   ├── hispark_aiflylite_patch                # Hi3519AV200 芯片补丁
│   │   ├── 0001-kernel-hispark_aiflylite.patch  # 芯片基础支持
│   │   ├── 0002-kernel-compile-support.patch    # 编译支持
│   │   ├── 0003-support-eulerpi-uvc-and-ethernet.patch  # UVC 和以太网支持
│   │   ├── 0004-kernel-drm-support.patch        # DRM 显示支持
│   │   ├── 0005-kernel-dhcp-support.patch       # DHCP 支持
│   │   └── patch_hispark_aiflylite.sh           # 补丁应用脚本
│   └── prebuilts                              # 预编译头文件
├── LICENSE
├── OAT.xml
├── README.md
└── README_zh.md
```

## 补丁说明<a name="section_patch_desc"></a>

### common_patch - 通用补丁

- **hdf.patch**：HDF（Hardware Driver Foundation）驱动框架补丁，为内核添加 HDF 驱动框架支持。

### hispark_aifly_patch - Hi3403V100 芯片补丁

针对 Hi3403V100（hispark_aifly）开发板的内核补丁，按顺序应用：

1. **0001-kernel-hispark_aifly.patch** - 芯片基础支持，添加 Hi3403V100 芯片相关的基础内核代码
2. **0002-kernel-compile-support.patch** - 编译支持，修复内核编译相关问题
3. **0003-support-eulerpi-uvc-and-ethernet.patch** - UVC（USB Video Class）和以太网支持
4. **0004-kernel-drm-support.patch** - DRM（Direct Rendering Manager）显示支持
5. **0005-kernel-dhcp-support.patch** - DHCP 网络配置支持

补丁通过 `patch_hispark_aifly.sh` 脚本按顺序应用。

### hispark_aiflylite_patch - Hi3519AV200 芯片补丁

针对 Hi3519AV200（hispark_aiflylite）开发板的内核补丁，结构与 hispark_aifly_patch 类似，补丁通过 `patch_hispark_aiflylite.sh` 脚本按顺序应用。

## 使用说明<a name="section1393789267"></a>

OpenHarmony的Linux内核是基于开源Linux内核LTS 6.6.y分支上，回合CVE补丁和OpenHarmony特性。若要支持芯片的内核特性，则需要从开源Linux内核LTS上对应分支上，选取同一个版本或者版本号相近的内核源码。

前置步骤已将开源鸿蒙源码拷贝至`$(OUT_DIR)/kernel/${KERNEL_VERSION}`，接着说明内核补丁如何应用。

### 1. 合入HDF补丁

按照drivers/hdf_core/adapter/khdf/linux/patch_hdf.sh中HDF补丁应用方法，将kernel/linux/patches/linux-6.6/common_patch/hdf.patch应用到源码上，同时将依赖的三方软件和源码配置好、详情见patch_hdf.sh。

### 2. 配置依赖的bounds_checking_function软件

若编译linux-6.6内核时，则配套要修改bounds_checking_function/include/securec.h的stdarg.h。

```makefile
ifeq ($(KERNEL_VERSION), linux-6.6)
    sed -i 's/<stdarg.h>/<linux\/stdarg.h>/' $(KERNEL_SRC_TMP_PATH)/bounds_checking_function/include/securec.h
endif
```

### 3. 合入芯片平台适配鸿蒙内核基线的补丁

```makefile
$(hide) echo "apply kernel patch..."
$(hide) chmod 755 $(DEVICE_PATCH_DIR)/patch_$(DEVICE_NAME).sh
$(hide) cd $(KERNEL_SRC_TMP_PATH);$(DEVICE_PATCH_DIR)/patch_$(DEVICE_NAME).sh $(DEVICE_PATCH_DIR)
```

若有新增其它内核补丁文件，可继续配置在kernel/linux/patches/linux-6.6/hispark_aifly_patch路径下，同步修改shell脚本文件即可。

### 4. 将OpenHarmony内核特性的源码软链接至out目录下的内核临时编译目录

OpenHarmony内核新增的特性源代码目录在kernel/linux/common_modules，需要在编译时软链接至临时内核编译目录下。

```makefile
UNIFIED_COLLECTION_PATCH_FILE := ${OHOS_BUILD_HOME}/kernel/linux/common_modules/ucollection/apply_ucollection.sh
CODE_SIGN_PATCH_FILE := ${OHOS_BUILD_HOME}/kernel/linux/common_modules/code_sign/apply_code_sign.sh
HIDEADDR_PATCH_FILE=${OHOS_BUILD_HOME}/kernel/linux/common_modules/memory_security/apply_hideaddr.sh
NEWIP_PATCH_FILE=${OHOS_BUILD_HOME}/kernel/linux/common_modules/newip/apply_newip.sh
TZDRIVER_PATCH_FILE=${OHOS_BUILD_HOME}/kernel/linux/common_modules/tzdriver/apply_tzdriver.sh
XPM_PATCH_FILE=${OHOS_BUILD_HOME}/kernel/linux/common_modules/xpm/apply_xpm.sh
CED_PATCH_FILE=${OHOS_BUILD_HOME}/kernel/linux/common_modules/container_escape_detection/apply_ced.sh
QOS_AUTH_PATCH_FILE=${OHOS_BUILD_HOME}/kernel/linux/common_modules/qos_auth/apply_qos_auth.sh
DEC_PATCH_FILE=${OHOS_BUILD_HOME}/kernel/linux/common_modules/dec/apply_dec.sh
...
ifeq ($(UNIFIED_COLLECTION_PATCH_FILE), $(wildcard $(UNIFIED_COLLECTION_PATCH_FILE)))
    $(hide) $(UNIFIED_COLLECTION_PATCH_FILE) $(OHOS_BUILD_HOME) $(KERNEL_SRC_TMP_PATH) $(DEVICE_NAME) $(KERNEL_VERSION)
endif
ifeq ($(CODE_SIGN_PATCH_FILE), $(wildcard $(CODE_SIGN_PATCH_FILE)))
    $(hide) $(CODE_SIGN_PATCH_FILE) $(OHOS_BUILD_HOME) $(KERNEL_SRC_TMP_PATH) $(DEVICE_NAME) $(KERNEL_VERSION)
endif
ifeq ($(HIDEADDR_PATCH_FILE), $(wildcard $(HIDEADDR_PATCH_FILE)))
    $(hide) $(HIDEADDR_PATCH_FILE) $(OHOS_BUILD_HOME) $(KERNEL_SRC_TMP_PATH) $(DEVICE_NAME) $(KERNEL_VERSION)
endif
ifeq ($(NEWIP_PATCH_FILE), $(wildcard $(NEWIP_PATCH_FILE)))
    $(hide) bash $(NEWIP_PATCH_FILE) $(OHOS_BUILD_HOME) $(KERNEL_SRC_TMP_PATH) $(DEVICE_NAME) $(KERNEL_VERSION)
endif
ifeq ($(TZDRIVER_PATCH_FILE), $(wildcard $(TZDRIVER_PATCH_FILE)))
    $(hide) $(TZDRIVER_PATCH_FILE) $(OHOS_BUILD_HOME) $(KERNEL_SRC_TMP_PATH) $(DEVICE_NAME) $(KERNEL_VERSION)
endif
ifeq ($(XPM_PATCH_FILE), $(wildcard $(XPM_PATCH_FILE)))
    $(hide) $(XPM_PATCH_FILE) $(OHOS_BUILD_HOME) $(KERNEL_SRC_TMP_PATH) $(DEVICE_NAME) $(KERNEL_VERSION)
endif
ifeq ($(CED_PATCH_FILE), $(wildcard $(CED_PATCH_FILE)))
    $(hide) $(CED_PATCH_FILE) $(OHOS_BUILD_HOME) $(KERNEL_SRC_TMP_PATH) $(DEVICE_NAME) $(KERNEL_VERSION)
endif
ifeq ($(QOS_AUTH_PATCH_FILE), $(wildcard $(QOS_AUTH_PATCH_FILE)))
    $(hide) bash $(QOS_AUTH_PATCH_FILE) $(OHOS_BUILD_HOME) $(KERNEL_SRC_TMP_PATH) $(DEVICE_NAME) $(KERNEL_VERSION)
endif
ifeq ($(DEC_PATCH_FILE), $(wildcard $(DEC_PATCH_FILE)))
    $(hide) bash $(DEC_PATCH_FILE) $(OHOS_BUILD_HOME) $(KERNEL_SRC_TMP_PATH) $(DEVICE_NAME) $(KERNEL_VERSION)
endif
```

> **说明：** 
> 1. 当内核编译时，会将kernel/linux/linux-6.6的源代码拷贝至`$(OUT_DIR)/kernel/${KERNEL_VERSION}`，再进行打补丁的动作
> 2. 使用工程的全量编译命令，编译生成uImage内核镜像
>    ```bash
>    ./build.sh --product-name=ipcamera_hispark_aifly_linux --ccache --no-prebuilt-sdk --build-target build_kernel
>    ```
>    也可以选择指定编译的内核版本，默认以config.json文件配置为准
>    ```bash
>    --gn-args linux_kernel_version="linux-6.6"
>    ```
> 3. 本文基于Linux-6.6内核版本，不支持Linux-5.10

