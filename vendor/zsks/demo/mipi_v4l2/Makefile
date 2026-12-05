# Makefile -- MIPI-V4L2 for HiSpark pegasus (vendor/zsks/demo, GCC)
#
# 链路：VI 扩展通道 -> v4l2loopback -> OpenCV 读回/处理 -> VO -> HDMI
#
# ============================================================================
# 目录约定
# ============================================================================
#   deploy/         交付目录（**入库**）
#                     vi2vo_cv          主程序（make 时自动拷入）
#                     test_camera.sh    板端测试脚本
#                     v4l2loopback.ko   预编译内核模块
#                   整个目录拷到板端即可运行，不需要 bin/ ko/ 子目录。
#   build/          中间 .o（可删）
#   out/            链接产物；每次 make 会再拷一份到 deploy/
#   v4l2loopback/   ko 源码（0.15.4），make ko 的产物也落在这里
#
# ⚠ deploy/ 里放的是入库文件（预编译 ko + 测试脚本），所以本 Makefile
#   **不会 rm -rf deploy**，只就地覆盖单个文件，避免误删唯一的 ko。
#
# ============================================================================
# 自包含构建（重要）
# ============================================================================
# 本工程的所有中间产物（.o / .d）都落在本目录的 build/ 下，**不向 SDK 目录
# 写入任何文件**。原因是 demo/Makefile.param 里的 COMM_SRC 指向
# platform/.../mpp/sample/common/*.c，而默认规则 `$(COMM_OBJ): %.o : %.c`
# 会把 .o 生成在源文件旁边（即 SDK 目录里），污染共享 SDK。
#
# 所以本 Makefile 不用 ../smp_linux_user_space.mak 的默认规则，改为：
#   - 只 include ../Makefile.param 取得 CC/CXX/REL_LIB/MPI_LIBS/SDK_LIB 等变量
#   - 自己写编译/链接规则，.o 输出到 $(BUILD_DIR) 并用 VPATH 找源文件
#
# 前置条件：
#   本案例默认 SENSOR0_TYPE=OV_OS04A10_MIPI_4M_30FPS_12BIT。SDK 原版只带
#   hy_s0603，需 zsks 补丁提供 OV_OS04A10_* 枚举与 libsns_os04a10.so。
#   若未打补丁请执行：
#     cd ../../../zsks && ./patch_build.sh -gcc
#
# 用法（在编译服务器上）：
#   export PATH=/home/ruanrenyong/toolchains/openeuler_gcc_arm64le/bin:$PATH
#   make            # 编 vi2vo_cv -> out/vi2vo_cv，并拷一份到 deploy/
#   make deploy     # 同上 + 把 v4l2loopback/ 下新编的 ko 刷进 deploy/
#   make ko         # 编 v4l2loopback.ko（需内核源码树，编完自动刷到 deploy/）
#   make clean      # 清 build/ 与 out/（不碰 deploy 里的 ko 和脚本）
#
# 可用变量覆盖：
#   SENSOR0_TYPE=OV_OS04A10_MIPI_4M_30FPS_12BIT   (默认值，见 ../Makefile.param)
#   KO_KERNEL_ROOT=/path/to/linux-6.6.y           (make ko 用)
# ============================================================================

LLVM ?= 0

# 编译所需的公共变量（CC/CXX/COMM_SRC/COMM_INC/MPI_LIBS/SDK_LIB/CFLAGS）
include ../Makefile.param

# ---- 目标 ---------------------------------------------------------------
TARGET      := vi2vo_cv
TARGET_PATH := $(PWD)/out
BUILD_DIR   := $(PWD)/build
DEPLOY_DIR  := $(PWD)/deploy

# ---- OpenCV -------------------------------------------------------------
# 用 vendor 自带的 4.11（opensource/opencv/gcc），与板端镜像配套
# （板端 /lib 下已有 libopencv_*.so.411 全套）。
# 注意：原工程曾改用板端系统 OpenCV 4.6，是因为当时那版 4.11 读 /dev/videoN
# 首帧必崩（采集路径申请 MMZ 失败后空指针）。若本 SDK 实测也崩，可加 -y
# 绕开 I420 路径。
#
# 变量名加 ZSKS_ 前缀 —— SDK 的 Makefile.param 已 export OPENSOURCE_PATH，
# 这里若用同名会静默失效（指向 SDK 自己的 open_source 而不报错）。
ZSKS_OPENSOURCE := $(PWD)/../../../opensource
OPENCV_PATH     := $(ZSKS_OPENSOURCE)/opencv/gcc

CFLAGS   += -I$(PWD)
CFLAGS   += $(COMM_INC)
CFLAGS   += -Wno-psabi -I$(OPENCV_PATH)/include/opencv4 -I$(ZSKS_OPENSOURCE)/log_lib
CFLAGS   += -fcommon
CXXFLAGS += -fcommon

# ---- 源文件 -------------------------------------------------------------
# 本目录的 .cpp + SDK common 里的 .c（由 Makefile.param 的 COMM_SRC 给出，
# 含 sdk_init.c / sdk_exit.c —— user_space 模式必需，漏了会一启动就段错误）。
LOCAL_SRCS := $(PWD)/$(TARGET).cpp
COMM_SRCS  := $(COMM_SRC)

# .o 全部输出到 build/，用 VPATH 让 make 能找到源文件
LOCAL_OBJS := $(patsubst %.cpp,$(BUILD_DIR)/%.o,$(notdir $(LOCAL_SRCS)))
COMM_OBJS  := $(patsubst %.c,$(BUILD_DIR)/%.o,$(notdir $(COMM_SRCS)))
OBJS       := $(LOCAL_OBJS) $(COMM_OBJS)

VPATH := $(PWD):$(COMMON_DIR)

# ---- v4l2loopback.ko ----------------------------------------------------
# 板端内核是 6.6.86（vermagic: 6.6.86 SMP mod_unload aarch64），
# 与 SDK 自带的 4.19.90 ko 不匹配，必须用 6.6.86 内核树重编。
#
# 内核树缺失时 make ko 只打印指引，不报错中断
# （已编好的 ko 在 deploy/v4l2loopback.ko，可直接用）。
# 注意：不能用变量名 KERNEL_ROOT —— SDK 的 Makefile.linux.param 已 export 它，
# 这里再赋值不会生效（?= 遇到已定义变量直接跳过）。
KO_KERNEL_ROOT ?= $(PWD)/../../../../platform/ss928v100_gcc/open_source/linux/linux-6.6.y
KO_SYMVERS    := $(abspath $(KO_KERNEL_ROOT))/Module.symvers
KO_SRC_DIR    := $(PWD)/v4l2loopback
KO_BUILT      := $(KO_SRC_DIR)/v4l2loopback.ko
KO_DEPLOY     := $(DEPLOY_DIR)/v4l2loopback.ko

.PHONY: all deploy_main ko deploy clean ko_clean help

all: $(TARGET) deploy_main

$(TARGET): $(OBJS) | $(TARGET_PATH)
	@echo ... ld $@
	@$(CXX) $(CFLAGS) $(CXXFLAGS) -L$(REL_LIB) -L$(REL_LIB)/svp_npu -lpthread -lm \
	    -L$(OPENCV_PATH)/lib \
	    -o $(TARGET_PATH)/$@ $(OBJS) \
	    -Wl,-rpath-link=$(REL_LIB) -Wl,-rpath-link=$(REL_LIB)/svp_npu \
	    -Wl,--disable-new-dtags -Wl,--start-group \
	    $(MPI_LIBS) $(SDK_LIB) \
	    -lopencv_core -lopencv_imgproc -lopencv_imgcodecs -lopencv_videoio \
	    -lsecurec -Wl,--end-group
	@echo ... $@
	@echo =================  mipi_v4l2 build success  =================

# 主程序再放一份到 deploy/（deploy 是交付目录，整目录拷到板端即可）
# 用 phony 目标保证：即使 out/ 里的二进制是最新的，也会刷新 deploy/ 副本。
deploy_main: $(TARGET) | $(DEPLOY_DIR)
	@cp -f $(TARGET_PATH)/$(TARGET) $(DEPLOY_DIR)/
	@echo ... deploy/$(TARGET)

$(BUILD_DIR)/%.o: %.cpp | $(BUILD_DIR)
	@echo @@@ c++ $<
	@$(CXX) $(CFLAGS) $(CXXFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: %.c | $(BUILD_DIR)
	@echo @@@ cc $<
	@$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR) $(TARGET_PATH) $(DEPLOY_DIR):
	@mkdir -p $@

# ---- 内核模块 -----------------------------------------------------------
ko:
	@if [ ! -d "$(KO_KERNEL_ROOT)" ]; then \
	    echo ""; \
	    echo "!! 找不到 6.6.86 内核源码树，无法编译 v4l2loopback.ko"; \
	    echo "   期望位置: $(KO_KERNEL_ROOT)"; \
	    echo ""; \
	    echo "   编译 .ko 必须有内核构建树（提供 Kbuild/include/Module.symvers），"; \
	    echo "   SDK 只带了 patch，源码需自行获取。步骤："; \
	    echo ""; \
	    echo "     cd ../../../../platform/ss928v100_gcc/open_source/linux"; \
	    echo "     curl -fLO https://mirrors.tuna.tsinghua.edu.cn/kernel/v6.x/linux-6.6.86.tar.gz"; \
	    echo "     make -j32 KERNEL_CFG=ss928v100_emmc_defconfig CHIP=ss928v100 \\"; \
	    echo "          OSDRV_CROSS=aarch64-openeuler-linux-gnu"; \
	    echo "     cd linux-6.6.y && make -j32 ARCH=arm64 \\"; \
	    echo "          CROSS_COMPILE=aarch64-openeuler-linux-gnu- modules"; \
	    echo "     cd -; make ko"; \
	    echo ""; \
	    echo "   注意：会占用约 1.8G 空间，且需要在 mipi_v4l2 目录之外生成文件。"; \
	    echo ""; \
	    echo "   现有的 deploy/v4l2loopback.ko 已编好、vermagic 与板端一致，可直接用。"; \
	    echo ""; \
	    exit 1; \
	fi
	@if [ ! -f "$(KO_SYMVERS)" ]; then \
	    echo "!! 缺 $(KO_SYMVERS)"; \
	    echo "   内核树只编了 vmlinux/uImage，未生成 Module.symvers，"; \
	    echo "   否则 modpost 阶段会报大量 undefined 符号。执行："; \
	    echo ""; \
	    echo "     cd $(KO_KERNEL_ROOT)"; \
	    echo "     make -j32 ARCH=arm64 CROSS_COMPILE=$(CROSS) modules"; \
	    echo ""; \
	    exit 1; \
	fi
	$(MAKE) -C $(KO_KERNEL_ROOT) M=$(KO_SRC_DIR) ARCH=arm64 \
	    CROSS_COMPILE=$(CROSS) modules
	@cp -f $(KO_BUILT) $(KO_DEPLOY)
	@echo "... deploy/v4l2loopback.ko"
	@ls -lh $(KO_DEPLOY)

# ---- 打包部署 -----------------------------------------------------------
# deploy/ 是交付目录，脚本与预编译 ko 本来就在里面，这里只刷新：
#   1) 主程序（由 all -> deploy_main 负责）
#   2) v4l2loopback/ 下新编的 ko（若存在）
deploy: all
	@if [ -f $(KO_BUILT) ]; then \
	    cp -f $(KO_BUILT) $(KO_DEPLOY); \
	    echo "... deploy/v4l2loopback.ko (用 v4l2loopback/ 下新编的)"; \
	else \
	    echo "... deploy/v4l2loopback.ko (沿用已有预编译件，未重编)"; \
	fi
	@echo "=== deploy/ ==="; ls -lh $(DEPLOY_DIR)
	@echo "=== 整目录上板 ==="
	@echo "scp -r $(DEPLOY_DIR)/* root@192.168.137.2:/root/mipi-v4l2/"

# ---- 清理 ---------------------------------------------------------------
# 只删本目录的产物，不碰 SDK 目录；deploy/ 里的脚本与 ko 是入库文件，保留。
clean:
	@rm -rf $(BUILD_DIR) $(TARGET_PATH)
	@rm -f $(PWD)/*.o
	@rm -f $(DEPLOY_DIR)/$(TARGET)
	@echo "已清 build/ out/ deploy/$(TARGET)（deploy 下的 ko 与脚本保留）"

ko_clean:
	@if [ -d "$(KO_KERNEL_ROOT)" ]; then \
	    $(MAKE) -C $(KO_KERNEL_ROOT) M=$(KO_SRC_DIR) ARCH=arm64 \
	        CROSS_COMPILE=$(CROSS) clean; \
	else \
	    rm -f $(KO_SRC_DIR)/*.o $(KO_SRC_DIR)/*.ko $(KO_SRC_DIR)/*.mod* \
	          $(KO_SRC_DIR)/Module.symvers $(KO_SRC_DIR)/modules.order; \
	fi
	@echo "ko 中间产物已清（deploy/v4l2loopback.ko 保留）"

help:
	@echo "make            编译 vi2vo_cv -> out/vi2vo_cv，并拷一份到 deploy/"
	@echo "make deploy     全编 + 把 v4l2loopback/ 下新编的 ko 刷进 deploy/"
	@echo "make ko         编译 v4l2loopback.ko（需 6.6.86 内核树），自动刷进 deploy/"
	@echo "make clean      清 build/ 与 out/（不碰 deploy 里的 ko 和脚本）"
	@echo "make ko_clean   清 v4l2loopback/ 下的 ko 中间产物"
