LLVM ?= 0

ifeq ($(LLVM), 1)
    COMPILE_CHAIN := clang
else
    COMPILE_CHAIN := gcc
endif

# 编译所需的公共文件
include ../Makefile.param
OPENSOURCE_PATH := $(PWD)/../../../opensource
OPENCV_PATH := $(OPENSOURCE_PATH)/opencv/$(COMPILE_CHAIN)

# 编译后生成的可执行文件名
TARGET := main

TARGET_PATH := $(PWD)/out

# 编译此工程需要包含的头文件
CFLAGS += -I$(PWD)
CFLAGS += -Wno-psabi -I$(OPENCV_PATH)/include/opencv4 -I$(OPENSOURCE_PATH)/log_lib
CFLAGS   += -fcommon
CXXFLAGS += -fcommon
# 编译此工程需要依赖的.c或.cpp文件
SMP_SRCS += $(wildcard $(PWD)/*.c)

# 编译此工程需要依赖的.cpp文件
CXX_SRCS += $(PWD)/main.cpp

# 编译此工程需要包含的库和宏
CFLAGS += -O3 -g -Wall -DUSE_USB_CAMERA
CFLAGS += -fstack-protector-strong 
MPI_LIBS += -L$(OPENCV_PATH)/lib
MPI_LIBS += -lopencv_calib3d
MPI_LIBS += -lopencv_core
MPI_LIBS += -lopencv_dnn
MPI_LIBS += -lopencv_features2d
MPI_LIBS += -lopencv_flann
MPI_LIBS += -lopencv_gapi
MPI_LIBS += -lopencv_highgui
MPI_LIBS += -lopencv_imgcodecs
MPI_LIBS += -lopencv_imgproc
MPI_LIBS += -lopencv_ml
MPI_LIBS += -lopencv_objdetect
MPI_LIBS += -lopencv_photo
MPI_LIBS += -lopencv_stitching
MPI_LIBS += -lopencv_video
MPI_LIBS += -lopencv_videoio

# 编译工程所需的mk文件

include ../smp_linux_user_space.mak
