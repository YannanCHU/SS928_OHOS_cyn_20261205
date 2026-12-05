# 声明cmake解释器的最低版本
cmake_minimum_required(VERSION 3.16)

# set(CMAKE_CXX_FLAGS "-static") 

# 添加调试标志
set(CMAKE_BUILD_TYPE Debug)

project(demos_for_opencv_operator)

set(CMAKE_INSTALL_PREFIX "${CMAKE_CURRENT_SOURCE_DIR}/out/$ENV{CUST_BUILD_VARIANT}")

################################################################################
# 优化后的OpenCV库 - 直接链接，不依赖cmake配置文件
get_filename_component(PROJECT_ROOT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../.." ABSOLUTE)
set(OpenCV_ROOT_DIR "${PROJECT_ROOT_DIR}/opensource/opencv/$ENV{CUST_BUILD_VARIANT}")
set(MPP_ROOT_DIR "${PROJECT_ROOT_DIR}/../platform/ss928v100_$ENV{CUST_BUILD_VARIANT}/smp/a55_linux/mpp/out/lib")

# 设置 RPATH，确保链接时和运行时能找到依赖库
set(CMAKE_BUILD_RPATH "${MPP_ROOT_DIR}:${MPP_ROOT_DIR}/svp_npu:${OpenCV_ROOT_DIR}/lib")
set(CMAKE_INSTALL_RPATH "${MPP_ROOT_DIR}:${MPP_ROOT_DIR}/svp_npu:${OpenCV_ROOT_DIR}/lib")
set(CMAKE_BUILD_RPATH_USE_ORIGIN TRUE)

# OpenCV头文件路径
set(OpenCV_INCLUDE_DIRS "${OpenCV_ROOT_DIR}/include/opencv4")

# 库目录
link_directories(
    "${OpenCV_ROOT_DIR}/lib"
    "${MPP_ROOT_DIR}"
    "${MPP_ROOT_DIR}/svp_npu"
    "$ENV{dir_for_install_opencv_on_cloud}/lib"
)

# 需要链接的MPP库
set(MPP_LIBS
    ss_mpi ss_ae ss_isp ot_isp ss_awb ss_dehaze ss_extend_stats ss_drc ss_ldci ss_crb ss_bnr ss_calcflicker ss_ir_auto ss_acs
    sns_hy_s0603 sns_os08a20 sns_imx347_slave sns_os04a10 sns_sc450ai sns_sc450ai_2l
    ss_voice_engine ss_upvqe ss_dnvqe aac_comm aac_enc aac_dec aac_sbr_enc aac_sbr_dec
    vqe_res vqe_record vqe_hpf vqe_anr vqe_aec vqe_agc vqe_eq vqe_talkv2
    ss_hdmi ss_dpu_match ss_dpu_rect ss_mau ss_ive ss_pqp securec
    svp_acl
    protobuf-c dl
    ot_osal ot_base ot_sys ot_chnl ot_rgn ot_vpp ot_vo ot_vgs ot_vpss ot_vdec ot_h265e ot_h264e ot_jpege ot_venc ot_vedu ot_vi ot_mpi_isp ot_rc ot_jpegd ot_vfmw ot_gdc ot_dis ot_irq ot_sensor_i2c ot_sensor_spi ot_pwm ot_piris ot_aio ot_ai ot_ao ot_aenc ot_adec ot_acodec
)

# 需要链接的OpenCV库
set(OpenCV_LIBS
    opencv_gapi
    opencv_highgui
    opencv_ml
    opencv_objdetect
    opencv_photo
    opencv_stitching
    opencv_video
    opencv_videoio
    opencv_imgcodecs
    opencv_dnn
    opencv_calib3d
    opencv_features2d
    opencv_flann
    opencv_imgproc
    opencv_core
)

# 头文件到哪里去找
include_directories(
    "${OpenCV_INCLUDE_DIRS}"
    "$ENV{dir_for_log_lib}"
)

link_libraries("${OpenCV_LIBS}" "${MPP_LIBS}")

# 自动添加所有以数字开头的子目录（须为目录且含 CMakeLists.txt）
file(GLOB _opencv_ive_demo_dirs RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}" "[0-9]*")
list(SORT _opencv_ive_demo_dirs)
foreach(_d IN LISTS _opencv_ive_demo_dirs)
  if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/${_d}"
      AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${_d}/CMakeLists.txt")
    add_subdirectory("${_d}")
  endif()
endforeach()

install(PROGRAMS "${CMAKE_CURRENT_SOURCE_DIR}/cust_stat.sh"
  DESTINATION .
)

