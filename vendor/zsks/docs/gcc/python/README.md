# Python3移植

## 1、软硬件环境
开发板：
交叉编译工具链：openEuler aarch64 GCC（`aarch64-openeuler-linux-gnu-gcc`）

编译链路径：`/home/gmy/openeuler/openeuler_gcc_arm64le/bin`（根据实际修改）

移植的Python版本：Python-3.13.2

工作目录：`/home/gmy/pegasus/vendor/opensource`

## 2、配置python环境

* 为了满足python3.13.2的移植要求，我们需要先把服务器的python版本改为3.13.2
* **步骤1**：在服务器的命令行终端执行下面的命令，下载python3.13.2并安装

```shell
cd /root/pegasus/vendor/opensource

wget https://www.python.org/ftp/python/3.13.2/Python-3.13.2.tgz

tar -xvzf Python-3.13.2.tgz
rm Python-3.13.2.tgz

cd Python-3.13.2

./configure --enable-optimizations  --enable-shared

make -j$(nproc) && make altinstall
```



## 3.安装依赖软件

### 步骤1： 安装依赖软件包

* 在服务器的命令行执行下面的命令，下载移植python所需软件
* 注意：由于本文档环境是root用户，请根据自己的实际服务器环境，选择是否需要在命令前加sudo

```sh
apt-get update && apt-get upgrade -y
apt-get install openssl libssl-dev  gcc make cmake -y
```

### 步骤2：交叉编译依赖第三方软件

**注意：**在交叉编译之前，请确保 openEuler 交叉编译工具链可用（能执行 `aarch64-openeuler-linux-gnu-gcc -v`），并准备好可用的 `SYSROOT`（能包含目标侧的头文件与基础库）。

#### 1、zlib的交叉编译

* 在服务器的命令行执行下面的命令，进行zlib的交叉编译

```sh
# 由于zlib也属于第三方软件，可以在opensource目录下进行移植
cd pegasus/vendor/opensource/

# 如果使用wget下载失败，可以通过浏览器下载最新版本
wget http://zlib.net/zlib-1.3.2.tar.gz

tar -xvf zlib-1.3.2.tar.gz	
rm zlib-1.3.2.tar.gz	

cd zlib-1.3.2

# 根据你的 gcc -v 输出，工具链位于 /home/gmy/openeuler/openeuler_gcc_arm64le/bin
export TOOLCHAIN_BIN="/home/gmy/openeuler/openeuler_gcc_arm64le/bin"
export CROSS_PREFIX="aarch64-openeuler-linux-gnu"

# 自动获取 SYSROOT 路径 (利用 gcc --print-sysroot)
export SYSROOT="$(${TOOLCHAIN_BIN}/${CROSS_PREFIX}-gcc --print-sysroot)"

# 定义编译器命令 (注入 sysroot)
export CC="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-gcc --sysroot=${SYSROOT}"
export CXX="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-g++ --sysroot=${SYSROOT}"

echo "Using Sysroot: ${SYSROOT}"
echo "Using Compiler: ${CC}"


./configure --prefix=$PWD/install 

sed -i "s|^LDSHARED=.*|LDSHARED=${CC} -shared -Wl,-soname,libz.so.1,--version-script,zlib.map|" Makefile

make -j$(nproc)

make install
```

![image-20251009171708407](./pic/image-20260429153502179.png)

![image-20260429153542749](./pic/image-20260429153542749.png)

![image-20260429153526589](./pic/image-20260429153526589.png)

#### 2、openssl的交叉编译

* 在服务器的命令行执行下面的命令，进行openssl的交叉编译

```sh
wget https://github.com/openssl/openssl/archive/refs/tags/OpenSSL_1_1_1w.tar.gz

tar -xvf OpenSSL_1_1_1w.tar.gz	
rm OpenSSL_1_1_1w.tar.gz

cd openssl-OpenSSL_1_1_1w

perl Configure linux-aarch64 --prefix=$PWD/install --openssldir=$PWD/install/ssl \
    -Wl,--sysroot=${SYSROOT} \
    -L${SYSROOT}/usr/lib -L${SYSROOT}/lib

make CC="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-gcc --sysroot=${SYSROOT}" -j$(nproc)

make install
```

![image-20260429153601363](./pic/image-20260429153601363.png)

### 3、autoconf的交叉编译

* 在服务器的命令行执行下面的命令，进行autoconf的交叉编译

```sh
wget https://ftp.gnu.org/gnu/autoconf/autoconf-2.72.tar.gz
tar xzf autoconf-2.72.tar.gz
cd autoconf-2.72

# 2. 安装到用户目录
./configure --prefix=$HOME/local/autoconf-2.72
make -j$(nproc) && make install

# 3. 临时更新 PATH 使用新版
export PATH=$HOME/local/autoconf-2.72/bin:$PATH
```

![image-20260424120452038](pic/image-20260424120452038.png)

![image-20260424120421567](pic/image-20260424120421567.png)

![image-20260429153622822](./pic/image-20260429153622822.png)

#### 4、libffi的交叉编译

* 在服务器的命令行执行下面的命令，进行libffi的交叉编译

```sh
wget https://github.com/libffi/libffi/archive/refs/tags/v3.4.7.tar.gz

tar -xvf v3.4.7.tar.gz  
rm v3.4.7.tar.gz  
 
cd libffi-3.4.7/

apt-get install automake libtool -y

./autogen.sh
```



![image-20251009174953996](pic/image-20251009174953996.png)

* 保持config.sub文件之后，执行下面的命令，交叉编译libffi

```sh
# 1. 设置环境变量
export TOOLCHAIN_BIN="/home/gmy/openeuler/openeuler_gcc_arm64le/bin"
export CROSS_PREFIX="aarch64-openeuler-linux-gnu"
export SYSROOT="$(${TOOLCHAIN_BIN}/${CROSS_PREFIX}-gcc --print-sysroot)"

# 定义编译器 (注入 sysroot)
export CC="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-gcc --sysroot=${SYSROOT}"

# 2. 配置
./configure --prefix=$PWD/install --host=aarch64-openeuler-linux-gnu

# 3. 编译与安装
make -j$(nproc)
make install
```

![image-20251009175854834](pic/image-20251009175854834.png)

![image-20260429153701914](./pic/image-20260429153701914.png)

#### 5、libuuid的交叉编译

* 在服务器的命令行执行下面的命令，进行libuuid的交叉编译

```sh
# --- 1. 下载源码 (绕过 SourceForge 重定向) ---
# SourceForge 的 wget 重定向经常失败，直接指定镜像源或使用 -L 参数
wget -L https://downloads.sourceforge.net/project/libuuid/libuuid-1.0.3.tar.gz

# --- 2. 解压与清理 ---
tar -xzf libuuid-1.0.3.tar.gz
rm libuuid-1.0.3.tar.gz
cd libuuid-1.0.3

# --- 3. 设置环境变量 ---
export TOOLCHAIN_BIN="/home/gmy/openeuler/openeuler_gcc_arm64le/bin"
export CROSS_PREFIX="aarch64-openeuler-linux-gnu"
export SYSROOT="$(${TOOLCHAIN_BIN}/${CROSS_PREFIX}-gcc --print-sysroot)"
export CC="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-gcc --sysroot=${SYSROOT}"
export CXX="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-g++ --sysroot=${SYSROOT}"
export AR="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-ar"
export RANLIB="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-ranlib"

# --- 4. 关键修复：替换过时的 config.guess/sub ---
# libuuid 1.0.3 自带的 config.guess 太老，无法识别 aarch64
echo "Fixing config.guess and config.sub..."
wget -O config.guess 'https://git.savannah.gnu.org/gitweb/?p=config.git;a=blob_plain;f=config.guess;hb=HEAD' --no-check-certificate
wget -O config.sub 'https://git.savannah.gnu.org/gitweb/?p=config.git;a=blob_plain;f=config.sub;hb=HEAD' --no-check-certificate

# --- 5. 配置 (注意：libuuid 不支持 --enable-shared，需要修改 Makefile) ---
./configure --prefix=$PWD/install \
            --host=${CROSS_PREFIX} \
            CC="${CC}"

# --- 6. 修补 Makefile 强制生成共享库 (Shared Library) ---
# 默认 configure 只生成静态库，我们需要手动干预
sed -i 's/^all:/all: shared/' Makefile
echo "shared: libuuid.so.1" >> Makefile

# --- 7. 编译与安装 ---
make clean
make -j$(nproc) CC="${CC}" AR="${AR}" RANLIB="${RANLIB}"
make install
```

![image-20251009180509397](pic/image-20251009180509397.png)

![image-20260429153809443](./pic/image-20260429153809443.png)

#### 6、xz的交叉编译

* 在服务器的命令行执行下面的命令，进行xz的交叉编译

```sh
# --- 1. 下载与解压 ---
cd ../

# 使用备用镜像源，避免 SourceForge 的安全验证拦截
wget https://tukaani.org/xz/xz-5.2.5.tar.gz

# 解压并自动创建目录，解压后删除压缩包
tar -zxvf xz-5.2.5.tar.gz && rm xz-5.2.5.tar.gz
cd xz-5.2.5

# --- 2. 设置环境变量---
export TOOLCHAIN_BIN="/home/gmy/openeuler/openeuler_gcc_arm64le/bin"
export CROSS_PREFIX="aarch64-openeuler-linux-gnu"

# 自动获取 Sysroot 路径
export SYSROOT="$(${TOOLCHAIN_BIN}/${CROSS_PREFIX}-gcc --print-sysroot)"

# 设置编译器 (注入 Sysroot)
export CC="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-gcc --sysroot=${SYSROOT}"
export CXX="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-g++ --sysroot=${SYSROOT}"
export AR="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-ar"
export RANLIB="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-ranlib"

# --- 3. 配置 ---
./configure --prefix=$PWD/install \
            --host=${CROSS_PREFIX} \
            --enable-shared \
            --disable-static \
            CC="${CC}"

# --- 4. 编译与安装 ---
make clean
make -j$(nproc) CC="${CC}" AR="${AR}" RANLIB="${RANLIB}"
make install
```



![image-20251009181318999](pic/image-20251009181318999.png)

![image-20260429153840164](./pic/image-20260429153840164.png)

#### 7、readline的交叉编译

* 在服务器的命令行执行下面的命令，进行readline的交叉编译

```sh
#修改后
cd ../

# 下载与解压
wget https://mirrors.aliyun.com/gnu/readline/readline-8.2.tar.gz
tar xzf readline-8.2.tar.gz
rm readline-8.2.tar.gz
cd readline-8.2

# 设置环境变量 (修正为实际路径)
export TOOLCHAIN_BIN="/home/gmy/openeuler/openeuler_gcc_arm64le/bin"
export CROSS_PREFIX="aarch64-openeuler-linux-gnu"
export SYSROOT="$(${TOOLCHAIN_BIN}/${CROSS_PREFIX}-gcc --print-sysroot)"
export CC="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-gcc --sysroot=${SYSROOT}"

# --- 关键步骤 1: 修补 configure 脚本 ---
# Readline 的 configure 会尝试运行交叉编译的二进制文件，这会导致 "cannot execute binary file" 错误
# 我们需要强制 configure 跳过运行时测试
echo "ac_cv_func_working_alloca_h=yes" > config.cache
echo "ac_cv_lib_util_tgetent=no" >> config.cache
echo "ac_cv_func_tgetent=no" >> config.cache
echo "bash_cv_func_tgetent=yes" >> config.cache

# --- 关键步骤 2: 配置 ---
# 必须添加 --without-curses，因为我们只想要 readline 库本身，不需要链接 ncurses
./configure \
    --prefix=$PWD/install \
    --host=${CROSS_PREFIX} \
    --disable-install-examples \
    --without-curses \
    --cache-file=config.cache \
    CC="${CC}"

# --- 关键步骤 3: 修补 Makefile ---
# Readline 默认不支持 DESTDIR 或标准的安装路径变量，需要手动修补
# 强制静态库和动态库都编译
sed -i 's/^SHLIB_LIBNAME.*/SHLIB_LIBNAME=libreadline.so.8.2/' Makefile
sed -i 's/^SHLIB_NAME.*/SHLIB_NAME=libreadline.so.8/' Makefile
sed -i 's/^SHLIB_MAJOR.*/SHLIB_MAJOR=8/' Makefile

# --- 编译 ---
make -j$(nproc) SHLIB_LIBS=
make install
```

![image-20260429153954710](./pic/image-20260429153954710.png)

## 4、交叉编译python3.13.2

* 在服务器的命令行执行下面的命令，进行python3.13.2的交叉编译

```sh
#修改后：
cd ../

# 1. 下载与解压
wget https://www.python.org/ftp/python/3.13.2/Python-3.13.2.tgz
tar -xvzf Python-3.13.2.tgz
rm Python-3.13.2.tgz
cd Python-3.13.2
```

执行下面的命令，交叉编译python

```sh
# 2. 设置环境变量
export TOOLCHAIN_BIN="/home/gmy/openeuler/openeuler_gcc_arm64le/bin"
export CROSS_PREFIX="aarch64-openeuler-linux-gnu"
# 修复 SYSROOT 获取逻辑：如果命令失败，使用默认路径
export SYSROOT="$(${TOOLCHAIN_BIN}/${CROSS_PREFIX}-gcc --print-sysroot 2>/dev/null)"
: "${SYSROOT:=/home/gmy/openeuler/sysroot}"

# 3. 定义依赖库路径 (请根据你实际的解压目录调整 ../ 的层级)
# 假设所有源码包都在同级目录下
DEPS_INC="-I../zlib-1.3.2/install/include \
          -I../xz-5.2.5/install/include \
          -I../libffi-3.4.7/install/include \
          -I../readline-8.2/install/include \
          -I../libuuid-1.0.3/install/include \
          -I../openssl-OpenSSL_1_1_1w/install/include"

DEPS_LIB="-L../zlib-1.3.2/install/lib \
           -L../xz-5.2.5/install/lib \
           -L../libffi-3.4.7/install/lib \
           -L../readline-8.2/install/lib \
           -L../libuuid-1.0.3/install/lib \
           -L../openssl-OpenSSL_1_1_1w/install/lib"

# 4. 导出编译工具链
export CC="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-gcc"
export CXX="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-g++"
export AR="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-ar"
export LD="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-ld"
export RANLIB="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-ranlib"
export STRIP="${TOOLCHAIN_BIN}/${CROSS_PREFIX}-strip"

# 5. 编译与链接参数 (注入 sysroot 和 依赖库)
export CPPFLAGS="--sysroot=${SYSROOT} ${DEPS_INC}"
export CFLAGS="--sysroot=${SYSROOT} -fPIC ${DEPS_INC}"
export CXXFLAGS="--sysroot=${SYSROOT} -fPIC ${DEPS_INC}"
export LDFLAGS="--sysroot=${SYSROOT} ${DEPS_LIB} -Wl,-rpath-link=${SYSROOT}/lib64"

# 6. 开始配置与编译
make distclean >/dev/null 2>&1 || true

./configure \
  --host=${CROSS_PREFIX} \
  --build=x86_64-linux-gnu \
  --target=${CROSS_PREFIX} \
  --prefix="$PWD/install" \
  --disable-ipv6 \
  --with-openssl="$PWD/../openssl-OpenSSL_1_1_1w/install" \
  --with-build-python=python3.13 \
  ac_cv_file__dev_ptmx=yes \
  ac_cv_file__dev_ptc=yes \
  2>&1 | tee config.log.txt

# 检查 config.log.txt 中是否包含 "error" 或 "no"，确认 zlib, ssl 等模块是否找到
grep -i "zlib\|ssl\|crypto" config.log.txt
```

![image-20251009202143477](pic/image-20251009202143477.png)

![image-20251009202450693](pic/image-20251009202450693.png)

```sh
# 编译与安装
make -j$(nproc) 2>&1 | tee make.log.txt
make install 2>&1 | tee install.log.txt 
```

![image-20251009202940688](pic/image-20251009202940688.png)

![image-20251009203011267](pic/image-20251009203011267.png)

## 5.板端测试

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

### 步骤2：准备python依赖文件

* 1、将第4章交叉编译python3.13.2后，生成的install文件夹拷贝到你的NFS挂载目录（如果没有网线，SD卡也是可以挂载到开发板的）
* 2、执行下面的，命令将电脑的nfs目录挂载到开发板的/mnt目录下（注意：这里请根据自己的IP地址及NFS配置进行合理的修改）

```mk1.sh
mount -o nolock,addr=192.168.100.10 -t nfs 192.168.100.10:/d/nfs /mnt
```

![image-20251010100758153](pic/image-20251010100758153.png)

* 3、配置python的环境变量，确保python运行时能够找到依赖

```mk1.sh
export PATH=/root/zsks/python3.13_install/bin:$PATH
export PYTHONPATH=/root/zsks/python3.13_install/lib/python3.13:$PYTHONPATH
export LD_LIBRARY_PATH=/root/zsks/python3.13_install/lib/python3.13/lib-dynload:$LD_LIBRARY_PATH
```

![image-20260429154912217](./pic/image-20260429154912217.png)

### 步骤3：运行python代码

* 如果第一次移植python3，需要给python3添加可执行权限才能运行

```sh
chmod +x  /root/zsks/python3.13_install/bin/python3
```

* 输入python3，查看结果

![image-20260429155323972](./pic/image-20260429155323972.png)

* 在板端测试python代码，将下面的内容全部复制到 python_test.py 文件中

```python
#!/usr/bin/env python3
# -*- coding: utf-8 -*-

print("Hello, World!") 

import os
import sys
import datetime

def main():
    if sys.version_info < (3, 6):
        print("Error: Requires Python 3.6 or higher")
        sys.exit(1)
    
    current_time = datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S")
    user = os.getenv("USER", "unknown_user")

def multi_language():
    languages = {
        "Chinese": "ni hao shijie ",
        "Spanish": "?Hola Mundo!",
        "French": "Bonjour le monde!",
        "Japanese": "shijie nihao"
    }
    
    try:
        for lang, greeting in languages.items():
            print(f"{lang}: {greeting}")
    except UnicodeEncodeError:
        print("Encoding error detected. Try setting environment variable:")
        print("export PYTHONIOENCODING=utf-8")

if __name__ == "__main__":
    main()
    multi_language()
    
    # basic I/O
    input("\nPress Enter to exit...")
```

* 使用下面命令，运行python_test.py代码，查看现象，如果现象如下图所示，说明移植成功

```sh
python3 python_test.py
```

![image-20260429155359689](./pic/image-20260429155359689.png)

