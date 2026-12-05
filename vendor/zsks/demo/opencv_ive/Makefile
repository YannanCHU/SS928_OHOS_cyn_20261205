.PHONY: gcc clang

export dir_for_log_lib?= $(PWD)/../../../opensource/log_lib
dir_for_opencv?= $(PWD)/../../../opensource/opencv
clear_gcc:
	@echo "clear_gcc"
	@rm -rfd ./build/gcc
	@rm -rfd ./out/gcc

gcc: clear_gcc
	@mkdir -pv ./build/gcc
	@mkdir -pv ./out/gcc
	cd ./build/gcc \
		&& export CUST_BUILD_VARIANT=gcc \
 		&& cmake $(realpath .) -D CMAKE_TOOLCHAIN_FILE=$(realpath ./gcc.cmake) \
 		&& cmake --build .  \
  		&& cmake --install .

clear_clang:
	@echo "clear_clang"
	@rm -rfd ./build/clang
	@rm -rfd ./out/clang

clang: clear_clang
	@mkdir -pv ./build/clang
	@mkdir -pv ./out/clang
	cd ./build/clang \
		&& export CUST_BUILD_VARIANT=clang \
 		&& cmake $(realpath .) -D CMAKE_TOOLCHAIN_FILE=$(realpath ./clang.cmake) \
 		&& cmake --build .  \
  		&& cmake --install .

# ============================================================
# LLVM-based single-target build (only 001_dilate_demo)
# Pure Makefile - no cmake required
# Usage:
#   make LLVM=1 clean && make LLVM=1   # Build with clang
#   make LLVM=0 clean && make LLVM=0   # Build with gcc
# ============================================================
ifneq ($(LLVM),)

ifeq ($(LLVM),1)
    # --- Clang/LLVM toolchain ---
    # Auto-detect from known paths; override via: make LLVM=1 CLANG_BASE=/path/to/llvm/bin
    _CANDIDATE1 := $(PWD)/../../../../os/OpenHarmony/prebuilts/clang/ohos/linux-x86_64/llvm/bin
    _CANDIDATE2 := $(PWD)/../../../../../llvm/bin
    CLANG_BASE ?= $(or $(wildcard $(_CANDIDATE1)),$(wildcard $(_CANDIDATE2)))
    ifeq ($(CLANG_BASE),)
        $(error CLANG_BASE not found. Set it manually: make LLVM=1 CLANG_BASE=/path/to/llvm/bin)
    endif
    CXX      := $(CLANG_BASE)/aarch64-unknown-linux-ohos-clang++
    # Auto-detect sysroot; override via: make LLVM=1 SYSROOT=/path/to/sysroot
    _SYSROOT1 := $(PWD)/../../../../os/OpenHarmony/prebuilts/clang/ohos/linux-x86_64/sysroot
    _SYSROOT2 := $(PWD)/../../../../../sysroot
    _SYSROOT3 := $(CLANG_BASE)/../sysroot
    SYSROOT  ?= $(or $(wildcard $(_SYSROOT1)),$(wildcard $(_SYSROOT2)),$(wildcard $(_SYSROOT3)))
    CXXFLAGS := --target=aarch64-linux-ohos $(if $(SYSROOT),--sysroot=$(SYSROOT),) -Wno-unused-command-line-argument
    VARIANT  := clang
else ifeq ($(LLVM),0)
    # --- GCC toolchain ---
    GCC_BASE  ?= $(HOME)/openeuler_gcc_arm64le/bin
    CXX       := $(GCC_BASE)/aarch64-openeuler-linux-gnu-g++
    CXXFLAGS  :=
    VARIANT   := gcc
else
    $(error LLVM must be 0 or 1, got $(LLVM))
endif

# --- Paths ---
OPENCV_ROOT   := $(PWD)/../../../opensource/opencv/$(VARIANT)
MPP_LIB_DIR   := $(PWD)/../../../../platform/ss928v100_$(VARIANT)/smp/a55_linux/mpp/out/lib
LOG_LIB_DIR   := $(PWD)/../../../opensource/log_lib

# --- Include dirs ---
CXXFLAGS += -I$(OPENCV_ROOT)/include/opencv4
CXXFLAGS += -I$(LOG_LIB_DIR)

# --- Compile flags ---
CXXFLAGS += -Wall -g -std=c++14 -fPIC

# --- Source & output ---
SRC    := $(PWD)/001_dilate_demo/main_for_cxx.cpp
OUT    := $(PWD)/out/main

# --- Library search paths ---
LDFLAGS  := -L$(OPENCV_ROOT)/lib
LDFLAGS  += -L$(MPP_LIB_DIR)
LDFLAGS  += -L$(MPP_LIB_DIR)/svp_npu
LDFLAGS  += -Wl,-rpath-link=$(MPP_LIB_DIR)
LDFLAGS  += -Wl,-rpath-link=$(MPP_LIB_DIR)/svp_npu
LDFLAGS  += -Wl,-rpath-link=$(OPENCV_ROOT)/lib
LDFLAGS  += -Wl,--disable-new-dtags

# --- Link libraries (matching CMakeLists.txt) ---
OPENCV_LIBS := -lopencv_gapi -lopencv_highgui -lopencv_ml -lopencv_objdetect
OPENCV_LIBS += -lopencv_photo -lopencv_stitching -lopencv_video -lopencv_videoio
OPENCV_LIBS += -lopencv_imgcodecs -lopencv_dnn -lopencv_calib3d -lopencv_features2d
OPENCV_LIBS += -lopencv_flann -lopencv_imgproc -lopencv_core

MPP_LIBS := -lss_mpi -lss_ae -lss_isp -lot_isp -lss_awb -lss_dehaze
MPP_LIBS += -lss_extend_stats -lss_drc -lss_ldci -lss_crb -lss_bnr
MPP_LIBS += -lss_calcflicker -lss_ir_auto -lss_acs
MPP_LIBS += -lsns_hy_s0603 -lsns_os08a20 -lsns_imx347_slave
MPP_LIBS += -lsns_os04a10 -lsns_sc450ai -lsns_sc450ai_2l
MPP_LIBS += -lss_voice_engine -lss_upvqe -lss_dnvqe
MPP_LIBS += -laac_comm -laac_enc -laac_dec -laac_sbr_enc -laac_sbr_dec
MPP_LIBS += -lvqe_res -lvqe_record -lvqe_hpf -lvqe_anr -lvqe_aec
MPP_LIBS += -lvqe_agc -lvqe_eq -lvqe_talkv2
MPP_LIBS += -lss_hdmi -lss_dpu_match -lss_dpu_rect -lss_mau
MPP_LIBS += -lss_ive -lss_pqp -lsecurec -lsvp_acl -lprotobuf-c
MPP_LIBS += -lot_osal -lot_base -lot_sys -lot_chnl -lot_rgn
MPP_LIBS += -lot_vpp -lot_vo -lot_vgs -lot_vpss -lot_vdec
MPP_LIBS += -lot_h265e -lot_h264e -lot_jpege -lot_venc -lot_vedu
MPP_LIBS += -lot_vi -lot_mpi_isp -lot_rc -lot_jpegd -lot_vfmw
MPP_LIBS += -lot_gdc -lot_dis -lot_irq -lot_sensor_i2c
MPP_LIBS += -lot_sensor_spi -lot_pwm -lot_piris
MPP_LIBS += -lot_aio -lot_ai -lot_ao -lot_aenc -lot_adec -lot_acodec

SYS_LIBS := -lpthread -lm -ldl

# --- Build targets ---
.PHONY: clean build_single
.DEFAULT_GOAL := build_single

clean:
	@echo "Cleaning single build (LLVM=$(LLVM))..."
	@rm -f $(OUT)

build_single:
	@echo "Building 001_dilate_demo with $(VARIANT)..."
	@mkdir -pv $(PWD)/out
	$(CXX) $(CXXFLAGS) $(SRC) $(LDFLAGS) \
		-Wl,--start-group \
		$(OPENCV_LIBS) $(MPP_LIBS) $(SYS_LIBS) \
		-Wl,--end-group \
		-o $(OUT)
	@echo ================= opencv_ive build success =================

endif
