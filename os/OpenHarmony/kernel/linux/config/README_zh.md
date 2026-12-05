# Config组件<a name="ZH-CN_TOPIC_0000001102487950"></a>

-   [简介](#section11660541593)
-   [内核的Config组成模块](#section28381947133910)
-   [目录](#section161941989596)
-   [使用说明](#section1393789267)

## 简介<a name="section11660541593"></a>

OpenHarmony的Linux内核基于开源Linux内核LTS **6.6.y** 分支演进，在此基线基础上，回合CVE补丁及OpenHarmony特性，作为OpenHarmony Common Kernel基线。针对不同的芯片，各厂商合入对应的板级驱动补丁，完成对OpenHarmony的基线适配。

Linux社区LTS 6.6.y分支信息请查看[kernel官网](https://git.kernel.org/pub/scm/linux/kernel/git/stable/linux.git/log/?h=linux-6.6.y)。

## 目录<a name="section161941989596"></a>

```
kernel/linux/config
└── linux-6.6
    ├── base_defconfig                    # 内核必选模块或安全红线特性配置
    ├── type                              # 形态配置目录
    │   ├── small_defconfig               # 小型系统常用配置文件
    │   └── standard_defconfig            # 标准系统常用配置文件
    ├── hispark_aifly                     # Hi3403V100 平台配置目录
    │   └── arch
    │       ├── arm64_defconfig           # 芯片单板64位版本相关配置文件
    │       └── support_defconfig         # OpenHarmony 支持配置
    └── hispark_aiflylite                 # Hi3519AV200 平台配置目录
        └── arch
            ├── arm64_defconfig           # 芯片单板64位版本相关配置文件
            └── support_defconfig         # OpenHarmony 支持配置
```

## 内核的Config组成模块<a name="section28381947133910"></a>

1. 基础通用配置文件（base）：其中包含OpenHarmony特性依赖的内核必选模块以及安全红线特性等必须开启的配置项，其中配置不可被覆盖。如需新增、调整其中配置需上内核-sig例会进行评审。默认必选配置文件。

2. 系统形态配置文件（type）：针对不同的内核版本，config将给出不同内核版本的对应不同的系统的参考通用配置文件。必选配置文件，通过build\_type编译参数确定文件。

3. 芯片平台配置文件（chip）：由具体厂商提供的和芯片、单板相关的内核模块、驱动等配置，为必选配置文件，通过target\_cpu编译参数确定文件。


## 使用说明<a name="section1393789267"></a>

为了遵循社区的Config配置规则，采取Linux提供的合并defconfig配置文件的脚本scripts/kconfig/merge_config.sh进行多个配置文件覆盖合并，合并顺序越靠后覆盖优先级越高。

编译时，首先会将如下配置文件拷贝至`$(OUT_DIR)/kernel/${KERNEL_VERSION}`，然后按照顺序合并生成新的defconfig文件。

### 配置文件合并流程

以Hi3403V100为例，合并顺序如下：

```bash
# 拷贝配置文件到临时目录
cp -rf $(KERNEL_CONFIG_PATH)/. $(KERNEL_SRC_TMP_PATH)/

# 合并配置文件（按优先级从低到高）
bash $(KERNEL_SRC_TMP_PATH)/scripts/kconfig/merge_config.sh -O $(KERNEL_SRC_TMP_PATH)/arch/$(KERNEL_ARCH)/configs/ \
     -m $(KERNEL_SRC_TMP_PATH)/type/small_defconfig \
        $(KERNEL_SRC_TMP_PATH)/$(DEVICE_NAME)/arch/arm64_defconfig \
        $(KERNEL_SRC_TMP_PATH)/$(DEVICE_NAME)/arch/support_defconfig \
        $(KERNEL_SRC_TMP_PATH)/base_defconfig

# 重命名生成的配置文件
mv ${KERNEL_SRC_TMP_PATH}/arch/$(KERNEL_ARCH)/configs/.config ${KERNEL_SRC_TMP_PATH}/arch/$(KERNEL_ARCH)/configs/$(DEFCONFIG_FILE)

# 清理并应用配置
$(KERNEL_MAKE) -C $(KERNEL_SRC_TMP_PATH) ARCH=$(KERNEL_ARCH) $(KERNEL_CROSS_COMPILE) distclean
$(KERNEL_MAKE) -C $(KERNEL_SRC_TMP_PATH) ARCH=$(KERNEL_ARCH) $(KERNEL_CROSS_COMPILE) $(DEFCONFIG_FILE)
```

### 配置文件说明

1. **type/small_defconfig** - 小型系统常用配置文件，优先级最低
2. **$(DEVICE_NAME)/arch/arm64_defconfig** - 芯片单板arm64特性的内核配置文件，为SDK提供的defconfig文件重命名
3. **$(DEVICE_NAME)/arch/support_defconfig** - 适配鸿蒙内核linux-6.6编译和鼠标等外设配置文件，若有扩展特性，新增配置项可添加至此文件中
4. **base_defconfig** - OpenHarmony特性依赖的内核必选模块以及安全红线特性等必须开启的配置项，其中配置不可被覆盖，优先级最高

> **须知：** 
>
>由于OpenHarmony工程的编译构建流程中会拷贝kernel/linux/linux-\*\.\*的代码环境后进行打补丁动作，在使用OpenHarmony的版本级编译命令前，需要kernel/linux/linux-\*\.\*原代码环境。
>
>根据不同系统工程，编译完成后会在out目录下的kernel目录中生成对应实际编译的内核，基于此目录的内核，进行对应的config修改，将最后生成的\.config文件cp到config仓对应的路径文件里，即可生效。
>
>若要新增配置文件，也可放置在base_defconfig之前。
