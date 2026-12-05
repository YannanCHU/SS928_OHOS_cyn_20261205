# histart 自动更新系统设计与使用手册

## 1. 系统概述

`histart` 是一套为海思 (HiSilicon) Hi3403V100平台设计的自动固件烧录方案，实现了基于网络 (TFTP) 的一键式全自动更新；该方案解决了传统手动烧录过程繁琐、容易出错且难以维护多个分区表的问题。**目前只支持eMMC烧录。**

## 2. 系统架构

系统由两部分组成：
1.  **离线预处理器 (Host 端)**：`gen_hstart.py`。负责将 XML 分区表换算为 U-Boot 可执行的脚本。
2.  **在线执行引擎 (Target 端)**：`cmd_histart.c`。集成在 U-Boot 中的新命令 `histart`。

## 3. 集成步骤

### 3.1 预处理器配置 

在[`gen_hstart.py`](../../file/histart/gen_hstart.py)脚本顶部的配置区，可以根据实际硬件修改参数：

- `LOAD_ADDR_HEX`: 镜像文件在 DDR 中的加载基地址（默认 `0x41000000`）。
- `MAX_CHUNK_SIZE`: 单次下载的最大分段大小（默认 `256MB`），建议设为 DDR 容量的 1/4 到 1/2。
- `BLOCK_SIZE_BYTES`: eMMC 扇区大小（标准为 `512`）。

### 3.2 U-Boot 命令集成

**【注意】：这里以u-boot-2020.01为例。**

1. 将 [`cmd_histart.c`](../../file/histart/u-boot-2020.01/cmd/cmd_histart.c) 放置于 U-Boot 源码的 `cmd/` 目录下。

2.  修改 `cmd/Makefile`，添加：

    ```makefile
    obj-$(CONFIG_CMD_HISTART) += cmd_histart.o
    ```

    ![image-20260508203250622](./pic/image-20260508203250622.png)

3.  修改 `cmd/Kconfig`：在合适位置（如 config SYS_XTRACE命令后）添加配置定义：

    ```
    config CMD_HISTART
    	bool "histart - Hisilicon auto-start burn system"
    	default y
    	help
    	  This command enables the HiSilicon automatic firmware update system.
    	  It allows U-Boot to download and execute burn scripts from a TFTP
    	  server, supporting one-click multi-partition updates with CRC32
    	  verification and automatic reboot.
    ```

4.  配置并编译：执行 `make menuconfig` 并勾选 `histart` 命令，随后执行 `make`4. 测试与操作人员指南 (使用步骤)

    ![image-20260508203314336](./pic/image-20260508203314336.png)

## 4. 使用步骤

### 前提条件

- 开发板相关源码已编译完成，已形成烧录文件。

- 客户端（操作平台，例如Linux系统）部署了TFTP服务。

  1. windows安装Tftpd工具即可。

  2. Ubuntu安装Tftpd：

     ```bash
     apt-get update
     apt-get -y install tftpd-hpa
     mkdir /tftpboot
     chmod 777 /tftpboot
     ```

     `vim /etc/default/tftpd-hpa`修改以下内容： `TFTP_USERNAME="tftp" TFTP_DIRECTORY="/tftpboot" TFTP_ADDRESS="0.0.0.0:69" TFTP_OPTIONS="-l -c -s"` ，其中TFTP_DIRECTORY 指定文件存储路径。 -c 允许创建新文件。

     ![image-20260508204836125](./pic/image-20260508204836125.png)

     重启服务以应用配置：

     ```bash
     systemctl restart tftpd-hpa.service
     ```

- 客户端拥有python3环境。

- 使用串口线缆和网线连接客户端与开发板。

- 已经烧录了uboot镜像。

### 步骤 1：准备烧录相关文件

在客户端创建TFTP文件夹，将镜像文件和[`gen_hstart.py`](../../file/histart/gen_hstart.py)拷贝至TFTP文件夹内，生成histart脚本，进入TFTP文件夹目录执行下面命令。。

```bash
python3 gen_hstart.py path/to/emmc_burn_table.xml
```

**输出结果**：在 XML 所在目录下生成 `histart.txt` 和 `scripts/` 文件夹。

### 步骤 2：使用histart烧录

1. 重启板端，`ctrl+c`进入uboot。

2. 配置网络环境，（需根据情况修改serverip、ipaddr和gatewayip，确保能 ping 通服务器）：

   ```
   setenv serverip <server_ip>
   setenv ethaddr 00:cf:55:38:4f:0a
   setenv ipaddr <board_ip>
   setenv netmask 255.255.255.0
   setenv gatewayip <gateway_ip>
   ```

   ![image-20260508203713664](./pic/image-20260508203713664.png)

3. 执行histart烧录。

   ```bash
   histart
   ```

   ![image-20260508203728787](./pic/image-20260508203728787.png)

   **自动完成**：系统将自动依次下载并烧录所有分区。完成后，系统将自动执行 `reset` 重启设备。

   ![image-20260508203636216](./pic/image-20260508203636216.png)
