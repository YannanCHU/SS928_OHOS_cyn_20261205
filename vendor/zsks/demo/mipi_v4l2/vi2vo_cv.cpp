/*
 * vi2vo_cv.cpp —— OpenCV 链路：VI(ISP) → v4l2loopback 节点 → OpenCV 读回/处理 → VO → HDMI
 *
 *   线程 A（采集/写节点）
 *       ss_mpi_vi_get_chn_frame -> ss_mpi_sys_mmap_cached -> 色度换序（V→U，成标准 NV12）
 *       -> write(/dev/video3)
 *
 *   主线程（OpenCV 消费者 + 同进程显示）
 *       cv::VideoCapture(dev, CAP_V4L2).read()   ← 这一句就是"OpenCV 拉流"
 *       -> OpenCV 处理（示例：叠 HUD，可换成自己的处理）
 *       -> BGR→NV12 写进 VB 块 -> ss_mpi_vo_send_frame -> VO -> HDMI
 *
 * 为什么读和显示要在同一个进程：本版本 v4l2loopback 每方向独占（§6.2 文档），
 * 读侧只能有一个消费者 —— 所以"OpenCV 读节点"与"上 HDMI"必须落在同一进程里，
 * 本程序即为示例。要让外部程序（ffmpeg / 另一路 OpenCV）读节点，请用
 * `vi2vo -W` 当只写生产者。
 *
 * 用法：
 *   ./vi2vo_cv                       # 300 帧（左上角一行状态文字，证明"这帧过了 OpenCV"）
 *   ./vi2vo_cv -n 0                  # 一直跑（Ctrl-C 退出）
 *   ./vi2vo_cv -s /tmp/screen.raw    # 退出前抓一张 VO 屏输出（NV12，核对 HDMI）
 *
 * 说明：处理示例就是叠一个 HUD —— 换成你自己的处理（AI 推理/滤波…）只需改 do_process()。
 * 关键：读回用 CONVERT_RGB=0 + 手动 cvtColor(COLOR_YUV2BGR_NV12)。实测（2026-09-24）
 *   OpenCV 4.6 的 V4L2 后端对 NV12 设备内部按 NV21 语义解色度，默认 read() 给出的 BGR
 *   是 R/B 互换的 —— 会顺着 BGR→NV12 回写把整条链路变成"反色"。
 * 注：HUD 文字用英文 —— OpenCV Hershey 矢量字体不支持中文。
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <getopt.h>
#include <signal.h>
#include <time.h>
#include <fcntl.h>
#include <errno.h>
#include <pthread.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <linux/videodev2.h>

/* MPP 是 C 库：头文件与符号都要按 C 链接（否则 C++ 名字改编后链接不上） */
extern "C" {
#include "sample_comm.h"
}

/* 只引需要的模块：core(Mat/Scalar) / imgproc(处理) / videoio(VideoCapture) */
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/videoio.hpp>

#ifndef SENSOR0_TYPE
#define SENSOR0_TYPE OV_OS04A10_MIPI_4M_30FPS_12BIT
#endif

#define VO_LAYER        0
#define VO_CHN          0
#define VI_EXT_CHN      4
#define DEF_VI_DEPTH    2
#define RING_NUM        3
#define GET_FRAME_MS    200
#define SEND_FRAME_MS   1000
#define DEF_FRAMES      300
#define DEF_V4L2_DEV    "/dev/video3"

extern "C" {
extern td_void SDK_init(void);
extern td_void SDK_exit(void);
}

static volatile sig_atomic_t g_stop = 0;
static volatile sig_atomic_t g_writer_done = 0;
static volatile sig_atomic_t g_read_done = 0;   /* 读侧读完/退出 → 写侧随之收工 */
static volatile int g_written = 0;
static int g_vi_depth = DEF_VI_DEPTH;
static int g_quiet = 0;
static int g_use444 = 0;                        /* -y: 用 BGR2YUV(444)+手工降采样，绕开 I420 路径 */
static int g_diag_proc = 0, g_diag_conv = 0;    /* 前几帧打印诊断，定位崩溃点 */

/* ------------------------------------------------------------------ */
/* 显示侧 VB 环形缓冲（与 vi2vo.c 一致）                                */
/* ------------------------------------------------------------------ */
typedef struct {
    ot_vb_pool     pool = OT_VB_INVALID_POOL_ID;
    ot_vb_blk      blk[RING_NUM];
    td_phys_addr_t phys[RING_NUM];
    td_u8         *vir[RING_NUM];
    td_u32         blk_size;
    td_u32         frame_size;
    td_u32         width;
    td_u32         height;
    td_u32         stride;
    td_u32         blk_pool;
    td_bool        cached;
} vb_ring;

static vb_ring g_disp;

/* 帧关联环：写侧登记，OpenCV 侧取出，用来算端到端时延各段 */
#define FR_FIFO 64

typedef struct {
    td_u64 pts;
    td_u64 vi_age;
    td_u64 get_us;
    td_u64 write_us;
} frame_rec;

typedef struct {
    frame_rec slot[FR_FIFO];
    int       head = 0, tail = 0, cnt = 0;
    pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
} frame_fifo;

static frame_fifo g_fifo;

static void fifo_push(const frame_rec *r)
{
    pthread_mutex_lock(&g_fifo.lock);
    if (g_fifo.cnt < FR_FIFO) {
        g_fifo.slot[g_fifo.tail] = *r;
        g_fifo.tail = (g_fifo.tail + 1) % FR_FIFO;
        g_fifo.cnt++;
    } else {
        g_fifo.slot[g_fifo.head] = *r;
        g_fifo.head = (g_fifo.head + 1) % FR_FIFO;
        g_fifo.tail = (g_fifo.tail + 1) % FR_FIFO;
    }
    pthread_mutex_unlock(&g_fifo.lock);
}

static td_bool fifo_pop(frame_rec *r)
{
    td_bool ok = TD_FALSE;

    pthread_mutex_lock(&g_fifo.lock);
    if (g_fifo.cnt > 0) {
        *r = g_fifo.slot[g_fifo.head];
        g_fifo.head = (g_fifo.head + 1) % FR_FIFO;
        g_fifo.cnt--;
        ok = TD_TRUE;
    }
    pthread_mutex_unlock(&g_fifo.lock);
    return ok;
}

/* ------------------------------------------------------------------ */
/* 小工具                                                              */
/* ------------------------------------------------------------------ */
static void on_sig(int s) { (void)s; g_stop = 1; }

static td_u64 now_us(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (td_u64)ts.tv_sec * 1000000ULL + (td_u64)ts.tv_nsec / 1000ULL;
}

static td_s32 sys_init(const ot_size *sns_size)
{
    ot_vb_cfg vb_cfg;
    ot_vb_calc_cfg calc_cfg;
    ot_pic_buf_attr buf_attr;

    memset(&vb_cfg, 0, sizeof(vb_cfg));
    vb_cfg.max_pool_cnt = 128;

    buf_attr.width  = sns_size->width;
    buf_attr.height = sns_size->height;
    buf_attr.align  = OT_DEFAULT_ALIGN;
    buf_attr.bit_width = OT_DATA_BIT_WIDTH_8;
    buf_attr.pixel_format  = OT_PIXEL_FORMAT_YVU_SEMIPLANAR_420;
    buf_attr.compress_mode = OT_COMPRESS_MODE_SEG;
    ot_common_get_pic_buf_cfg(&buf_attr, &calc_cfg);
    vb_cfg.common_pool[0].blk_size = calc_cfg.vb_size;
    vb_cfg.common_pool[0].blk_cnt  = 30;

    buf_attr.pixel_format  = OT_PIXEL_FORMAT_RGB_BAYER_12BPP;
    buf_attr.compress_mode = OT_COMPRESS_MODE_LINE;
    ot_common_get_pic_buf_cfg(&buf_attr, &calc_cfg);
    vb_cfg.common_pool[1].blk_size = calc_cfg.vb_size;
    vb_cfg.common_pool[1].blk_cnt  = 15;

    return sample_comm_sys_init_with_vb_supplement(&vb_cfg, OT_VB_SUPPLEMENT_BNR_MOT_MASK);
}

static td_s32 vo_start(sample_vo_cfg *vo_cfg)
{
    td_s32 ret;

    ret = sample_comm_vo_get_def_config(vo_cfg);
    if (ret != TD_SUCCESS) {
        fprintf(stderr, "vo get def config failed (0x%x)\n", ret);
        return ret;
    }

    ret = sample_comm_vo_start_vo(vo_cfg);
    if (ret != TD_SUCCESS) {
        fprintf(stderr, "vo start failed (0x%x)：VO/HDMI 驱动是否已加载？\n", ret);
        return ret;
    }

    printf("VO 已启动: dev=%d HDMI %dx%d，layer %d chn %d 为未绑定用户通道\n",
           vo_cfg->vo_dev, vo_cfg->image_size.width, vo_cfg->image_size.height,
           VO_LAYER, VO_CHN);
    return TD_SUCCESS;
}

static td_s32 ring_init(vb_ring *b, td_u32 w, td_u32 h, td_u32 stride, td_bool cached)
{
    ot_pic_buf_attr buf_attr;
    ot_vb_calc_cfg calc_cfg;
    ot_vb_pool_cfg pool_cfg;
    int i;

    memset(&buf_attr, 0, sizeof(buf_attr));
    buf_attr.width  = w;
    buf_attr.height = h;
    buf_attr.align  = OT_DEFAULT_ALIGN;
    buf_attr.bit_width = OT_DATA_BIT_WIDTH_8;
    buf_attr.pixel_format  = OT_PIXEL_FORMAT_YVU_SEMIPLANAR_420;
    buf_attr.compress_mode = OT_COMPRESS_MODE_NONE;
    ot_common_get_pic_buf_cfg(&buf_attr, &calc_cfg);

    memset(&pool_cfg, 0, sizeof(pool_cfg));
    pool_cfg.blk_size   = calc_cfg.vb_size;
    pool_cfg.blk_cnt    = RING_NUM;
    pool_cfg.remap_mode = OT_VB_REMAP_MODE_NONE;

    b->pool = ss_mpi_vb_create_pool(&pool_cfg);
    if (b->pool == OT_VB_INVALID_POOL_ID) {
        fprintf(stderr, "ss_mpi_vb_create_pool failed\n");
        return TD_FAILURE;
    }

    b->blk_size   = (td_u32)calc_cfg.vb_size;
    b->width      = w;
    b->height     = h;
    b->stride     = stride;
    b->frame_size = stride * h * 3 / 2;
    b->cached     = cached;

    for (i = 0; i < RING_NUM; i++) {
        b->blk[i] = ss_mpi_vb_get_blk(b->pool, b->blk_size, TD_NULL);
        if (b->blk[i] == OT_VB_INVALID_HANDLE) {
            fprintf(stderr, "ss_mpi_vb_get_blk[%d] failed\n", i);
            return TD_FAILURE;
        }
        b->phys[i] = ss_mpi_vb_handle_to_phys_addr(b->blk[i]);
        b->blk_pool = (td_u32)ss_mpi_vb_handle_to_pool_id(b->blk[i]);
        b->vir[i]  = cached ? (td_u8 *)ss_mpi_sys_mmap_cached(b->phys[i], b->blk_size)
                            : (td_u8 *)ss_mpi_sys_mmap(b->phys[i], b->blk_size);
        if (b->vir[i] == TD_NULL) {
            fprintf(stderr, "ss_mpi_sys_mmap[%d] failed\n", i);
            return TD_FAILURE;
        }
    }

    printf("VB 池: %d 块 x %u B（一帧 %u B，%ux%u stride=%u，%s映射）\n",
           RING_NUM, b->blk_size, b->frame_size, w, h, stride,
           cached ? "cached" : "非cached");
    return TD_SUCCESS;
}

static void ring_deinit(vb_ring *b)
{
    int i;

    for (i = 0; i < RING_NUM; i++) {
        if (b->vir[i] != TD_NULL) {
            ss_mpi_sys_munmap(b->vir[i], b->blk_size);
            b->vir[i] = TD_NULL;
        }
        if (b->blk[i] != OT_VB_INVALID_HANDLE) {
            ss_mpi_vb_release_blk(b->blk[i]);
            b->blk[i] = OT_VB_INVALID_HANDLE;
        }
    }
    if (b->pool != OT_VB_INVALID_POOL_ID) {
        ss_mpi_vb_destroy_pool(b->pool);
        b->pool = OT_VB_INVALID_POOL_ID;
    }
}

static void ring_fill_frame(ot_video_frame_info *fi, const vb_ring *b, int idx)
{
    ot_video_frame *f = &fi->video_frame;

    memset(fi, 0, sizeof(*fi));
    fi->mod_id      = OT_ID_VGS;
    fi->pool_id     = b->blk_pool;
    f->width        = b->width;
    f->height       = b->height;
    f->field        = OT_VIDEO_FIELD_FRAME;
    f->color_gamut  = OT_COLOR_GAMUT_BT601;
    f->stride[0]    = b->stride;
    f->stride[1]    = b->stride;
    f->phys_addr[0] = b->phys[idx];
    f->phys_addr[1] = b->phys[idx] + (td_phys_addr_t)b->stride * b->height;
    f->virt_addr[0] = b->vir[idx];
    f->virt_addr[1] = b->vir[idx] + (td_u32)b->stride * b->height;
    /* 数据是 U 在前（标准 NV12）：VO 标签必须是 YUV_SEMIPLANAR_420（实测正确） */
    f->pixel_format = OT_PIXEL_FORMAT_YUV_SEMIPLANAR_420;
    f->video_format = OT_VIDEO_FORMAT_LINEAR;
    f->compress_mode = OT_COMPRESS_MODE_NONE;
    f->dynamic_range = OT_DYNAMIC_RANGE_SDR8;
    f->pts      = now_us();
    f->time_ref = f->pts;
}

/* VI 的 YVU_SEMIPLANAR_420 实际是 V 在前（与名字一致）；节点要标准 NV12（U 在前）。
 * 就地交换色度字节对（1080p 色度面 1MB，cached 映射下约 1.9ms/帧）。 */
static void swap_uv_inplace(td_u8 *vir, td_u32 stride, td_u32 height)
{
    td_u32 uv_size = stride * height / 2;
    td_u8 *uv = vir + (td_u32)stride * height;
    td_u32 k;

    for (k = 0; k + 1 < uv_size; k += 2) {
        td_u8 t = uv[k];

        uv[k] = uv[k + 1];
        uv[k + 1] = t;
    }
}

/* ------------------------------------------------------------------ */
/* 线程 A：VI 取帧 -> 写 v4l2loopback */
/* ------------------------------------------------------------------ */
typedef struct {
    ot_vi_pipe pipe;
    ot_vi_chn  chn;
    int        wfd;
} writer_arg;

static void *capture_write_thread(void *arg)
{
    writer_arg *a = (writer_arg *)arg;
    ot_video_frame_info frame;
    int ok = 0, drop = 0, err = 0, got = 0, mmap_err = 0;
    td_u64 t0 = now_us();
    td_u64 t_get = 0, t_map = 0, t_wr = 0, iv_sum = 0, prev = 0;

    /* 写侧一直写到"读侧读完"为止。有限帧数模式下若写侧先停，读侧会永远阻塞在
     * cap.read()（该后端不支持读超时属性，CAP_PROP_READ_TIMEOUT_MSEC 被忽略）→ 卡死。 */
    while (!g_stop && !g_read_done) {
        td_u32 size;
        td_phys_addr_t phys;
        td_u8 *vir;
        td_u64 ta, tb, tc, td_;
        frame_rec rec;
        td_u64 cur_pts = 0;

        memset(&rec, 0, sizeof(rec));

        ta = now_us();
        memset(&frame, 0, sizeof(frame));
        if (ss_mpi_vi_get_chn_frame(a->pipe, a->chn, &frame, GET_FRAME_MS) != TD_SUCCESS)
            continue;
        got++;
        tb = now_us();

        rec.pts = frame.video_frame.pts;
        rec.get_us = tb;
        if (ss_mpi_sys_get_cur_pts(&cur_pts) == TD_SUCCESS && cur_pts > rec.pts)
            rec.vi_age = cur_pts - rec.pts;

        size = (td_u32)frame.video_frame.stride[0] * frame.video_frame.height * 3 / 2;
        phys = frame.video_frame.phys_addr[0];

        vir = (td_u8 *)ss_mpi_sys_mmap_cached(phys, size);
        if (vir == TD_NULL) {
            mmap_err++;
            (void)ss_mpi_vi_release_chn_frame(a->pipe, a->chn, &frame);
            continue;
        }
        (void)ss_mpi_sys_flush_cache(phys, vir, size);
        /* VI 出 V 在前；节点要标准 NV12（U 在前）：就地交换色度字节对 */
        swap_uv_inplace(vir, (td_u32)frame.video_frame.stride[0], frame.video_frame.height);
        tc = now_us();

        {
            ssize_t n = write(a->wfd, vir, size);

            td_ = now_us();
            if (n == (ssize_t)size)
                ok++;
            else if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
                drop++;
            else {
                err++;
                if (err <= 3)
                    printf("[写节点] 失败: %s\n", strerror(errno));
            }
            g_written = ok;
        }
        /* 保险起见再刷一次（丢弃可能的脏行） */
        (void)ss_mpi_sys_flush_cache(phys, vir, size);
        ss_mpi_sys_munmap(vir, size);
        rec.write_us = td_;
        fifo_push(&rec);
        (void)ss_mpi_vi_release_chn_frame(a->pipe, a->chn, &frame);

        t_get += tb - ta;
        t_map += tc - tb;
        t_wr  += td_ - tc;
        if (prev != 0)
            iv_sum += ta - prev;
        prev = ta;

        if (!g_quiet && got % 60 == 0)
            printf("[写侧计时] 取帧 %.2fms mmap+flush+换序 %.2fms 写节点 %.2fms | 帧间隔 %.2fms (n=%d)\n",
                   t_get / 1000.0 / got, t_map / 1000.0 / got, t_wr / 1000.0 / got,
                   iv_sum / 1000.0 / (got - 1), got);
    }

    printf("[采集/写节点] 取帧 %d，写成功 %d / 丢帧 %d / mmap失败 %d / 写失败 %d，用时 %.2f s\n",
           got, ok, drop, mmap_err, err, (now_us() - t0) / 1000000.0);
    g_writer_done = 1;
    return NULL;
}

static int v4l2_open_write(const char *dev, td_u32 w, td_u32 h, td_u32 stride)
{
    struct v4l2_format fmt;
    int fd = open(dev, O_WRONLY | O_NONBLOCK);

    if (fd < 0) {
        fprintf(stderr, "打开 %s 失败: %s（insmod v4l2loopback 了吗？）\n", dev, strerror(errno));
        return -1;
    }

    memset(&fmt, 0, sizeof(fmt));
    fmt.type                 = V4L2_BUF_TYPE_VIDEO_OUTPUT;
    fmt.fmt.pix.width        = w;
    fmt.fmt.pix.height       = h;
    fmt.fmt.pix.pixelformat  = V4L2_PIX_FMT_NV12;
    fmt.fmt.pix.field        = V4L2_FIELD_NONE;
    fmt.fmt.pix.bytesperline = stride;
    fmt.fmt.pix.sizeimage    = stride * h * 3 / 2;
    if (ioctl(fd, VIDIOC_S_FMT, &fmt) < 0) {
        fprintf(stderr, "VIDIOC_S_FMT 失败: %s\n", strerror(errno));
        close(fd);
        return -1;
    }

    printf("[写侧] %s = %ux%u NV12 stride=%u size=%u\n", dev,
           fmt.fmt.pix.width, fmt.fmt.pix.height,
           fmt.fmt.pix.bytesperline, fmt.fmt.pix.sizeimage);
    return fd;
}

static void dump_screen(const char *path)
{
    ot_video_frame_info fi;
    td_u8 *vir;
    td_u32 size;
    FILE *fp;

    memset(&fi, 0, sizeof(fi));
    if (ss_mpi_vo_get_screen_frame(VO_LAYER, &fi, 1000) != TD_SUCCESS) {
        printf("取屏输出失败（跳过 -s）\n");
        return;
    }

    size = (td_u32)fi.video_frame.stride[0] * fi.video_frame.height * 3 / 2;
    vir = (td_u8 *)ss_mpi_sys_mmap(fi.video_frame.phys_addr[0], size);
    if (vir == TD_NULL) {
        printf("屏输出 mmap 失败\n");
    } else {
        fp = fopen(path, "wb");
        if (fp != NULL) {
            fwrite(vir, 1, size, fp);
            fclose(fp);
            printf("屏输出已存 %s: %ux%u stride=%u %u B\n", path,
                   fi.video_frame.width, fi.video_frame.height,
                   fi.video_frame.stride[0], size);
        }
        ss_mpi_sys_munmap(vir, size);
    }
    (void)ss_mpi_vo_release_screen_frame(VO_LAYER, &fi);
}

/* ------------------------------------------------------------------ */
/* OpenCV 处理：示例就是左上角叠一行状态文字（帧号/FPS），无边框。       */
/* 换成你自己的处理（AI 推理、滤波、画框…）只需改这个函数。             */
/* ------------------------------------------------------------------ */
static void do_process(cv::Mat &bgr, td_u64 n, double fps)
{
    char txt[128];

    /* 只在左上角叠一行状态文字（帧号/FPS）—— 原每帧轮换的彩框已去掉（2026-09-24 按需求） */
    snprintf(txt, sizeof(txt), "OpenCV %s via /dev/video3  frame %llu  %.1f fps",
             CV_VERSION, (unsigned long long)n, fps);
    cv::putText(bgr, txt, cv::Point(24, 56), cv::FONT_HERSHEY_SIMPLEX, 1.2,
                cv::Scalar(0, 255, 0), 2);
    if (g_diag_proc < 2) { printf("[diag] process(hud) ok\n"); fflush(stdout); g_diag_proc++; }
}

/* BGR -> NV12，直接按 stride 写进 VB 块（Y 平面逐行拷贝 + UV 交织） */
static void bgr_to_nv12_into(const cv::Mat &bgr, td_u8 *dst, td_u32 stride, td_u32 height)
{
    td_u32 w = (td_u32)bgr.cols;
    td_u32 h = (td_u32)bgr.rows;
    td_u32 r, k, n;
    cv::Mat i420((int)(h * 3 / 2), (int)w, CV_8UC1);

    /* I420 = Y | U | V（平面），NV12 = Y | UVUV...（交织） */
    cv::cvtColor(bgr, i420, cv::COLOR_BGR2YUV_I420);
    if (g_diag_conv < 2) { printf("[diag] cvtColor(BGR2YUV_I420) ok\n"); fflush(stdout); }

    for (r = 0; r < h; r++)
        memcpy(dst + (td_u32)r * stride, i420.data + (td_u32)r * w, w);

    {
        const td_u8 *u = i420.data + (td_u32)w * h;
        const td_u8 *v = u + (td_u32)w * h / 4;
        td_u8 *uv = dst + stride * height;

        n = w * h / 4;
        for (k = 0; k < n; k++) {
            uv[2 * k]     = u[k];
            uv[2 * k + 1] = v[k];
        }
    }
    if (g_diag_conv < 2) { printf("[diag] nv12(I420) 组装 ok %ux%u\n", w, h); fflush(stdout); g_diag_conv++; }
}

/* 备用转换（-y）：绕开 OpenCV 的 YUV420 代码路径 —— BGR2YUV(444) + 手工 2x2 降采样 + 交织。
 * vendor 版 imgproc 若在 I420 路径上崩，可用它对照/规避。 */
static void bgr_to_nv12_into_444(const cv::Mat &bgr, td_u8 *dst, td_u32 stride, td_u32 height)
{
    td_u32 w = (td_u32)bgr.cols;
    td_u32 h = (td_u32)bgr.rows;
    td_u32 x, y;
    cv::Mat yuv;   /* H x W x 3，ch0=Y ch1=U ch2=V */

    cv::cvtColor(bgr, yuv, cv::COLOR_BGR2YUV);
    if (g_diag_conv < 2) { printf("[diag] cvtColor(BGR2YUV 444) ok\n"); fflush(stdout); }

    for (y = 0; y < h; y++) {
        const td_u8 *s = yuv.ptr<td_u8>((int)y);
        td_u8 *d = dst + (td_u32)y * stride;

        for (x = 0; x < w; x++)
            d[x] = s[(td_u32)x * 3];
    }

    {
        td_u8 *uv = dst + stride * height;

        for (y = 0; y + 1 < h; y += 2) {
            const td_u8 *s0 = yuv.ptr<td_u8>((int)y);
            const td_u8 *s1 = yuv.ptr<td_u8>((int)y + 1);
            td_u8 *d = uv + (td_u32)(y / 2) * stride;

            for (x = 0; x + 1 < w; x += 2) {
                td_u32 i0 = (td_u32)x * 3, i1 = i0 + 3;
                td_u32 u = (td_u32)s0[i0 + 1] + s0[i1 + 1] + s1[i0 + 1] + s1[i1 + 1];
                td_u32 v = (td_u32)s0[i0 + 2] + s0[i1 + 2] + s1[i0 + 2] + s1[i1 + 2];

                d[x]     = (td_u8)((u + 2) >> 2);
                d[x + 1] = (td_u8)((v + 2) >> 2);
            }
        }
    }
    if (g_diag_conv < 2) { printf("[diag] nv12(444 路径) 组装 ok %ux%u\n", w, h); fflush(stdout); g_diag_conv++; }
}

/* ------------------------------------------------------------------ */
int main(int argc, char **argv)
{
    sample_vi_cfg vi_cfg;
    sample_vo_cfg vo_cfg;
    ot_vi_chn_attr chn_attr;
    ot_vi_ext_chn_attr ext_attr;
    ot_video_frame_info frame;
    ot_size sns_size;
    sample_sns_type sns_type = SENSOR0_TYPE;
    const char *dev = DEF_V4L2_DEV;
    const char *screen_path = NULL;
    int nframes = DEF_FRAMES;
    ot_vi_pipe pipe = 0;
    ot_vi_chn  chn  = 0;
    td_u32 w, h, stride;
    int wfd = -1, opt;
    cv::VideoCapture cap;
    int ring = 0, got = 0, send_err = 0, read_err = 0, idle = 0;
    int writer_started = 0;
    int writer_joined = 0;
    pthread_t wtid;
    writer_arg warg;
    td_s32 ret;

    while ((opt = getopt(argc, argv, "n:b:s:D:yqh")) != -1) {
        switch (opt) {
        case 'n': nframes = atoi(optarg); break;
        case 'b': dev = optarg; break;
        case 's': screen_path = optarg; break;
        case 'D': g_vi_depth = atoi(optarg); break;
        case 'y': g_use444 = 1; break;
        case 'q': g_quiet = 1; break;
        case 'h':
        default:
            printf("usage: %s [-n frames] [-b /dev/videoN] [-s screen.raw] "
                   "[-D vi_depth] [-y] [-q]\n", argv[0]);
            return 0;
        }
    }

    signal(SIGINT, on_sig);
    signal(SIGTERM, on_sig);

    setvbuf(stdout, NULL, _IOLBF, 0);

    printf("=== VI(ISP) -> V4L2(%s) -> [OpenCV %s 消费者（HUD 叠加）] -> VO -> HDMI ===\n",
           dev, CV_VERSION);

    SDK_init();

    sample_comm_vi_get_size_by_sns_type(sns_type, &sns_size);
    if (sys_init(&sns_size) != TD_SUCCESS)
        goto out_sdk;

    sample_comm_vi_get_default_vi_cfg(sns_type, &vi_cfg);
    ret = sample_comm_vi_start_vi(&vi_cfg);
    if (ret != TD_SUCCESS) {
        fprintf(stderr, "sample_comm_vi_start_vi failed (0x%x)\n", ret);
        goto out_sys;
    }

    memset(&chn_attr, 0, sizeof(chn_attr));
    if (ss_mpi_vi_get_chn_attr(pipe, chn, &chn_attr) != TD_SUCCESS) {
        fprintf(stderr, "get_chn_attr failed\n");
        goto out_vi;
    }
    chn_attr.depth = 2;
    ret = ss_mpi_vi_set_chn_attr(pipe, chn, &chn_attr);
    if (ret != TD_SUCCESS) {
        fprintf(stderr, "set_chn_attr(depth=2) failed (0x%x)\n", ret);
        goto out_vi;
    }

    if (vo_start(&vo_cfg) != TD_SUCCESS)
        goto out_vi;

    w      = vo_cfg.image_size.width;
    h      = vo_cfg.image_size.height;
    stride = w;
    printf("输出尺寸 %ux%u（VI 原始 %ux%u 由扩展通道在管线内缩放）\n",
           w, h, sns_size.width, sns_size.height);

    memset(&ext_attr, 0, sizeof(ext_attr));
    ext_attr.bind_chn        = chn;
    ext_attr.src_type        = OT_EXT_CHN_SRC_TYPE_TAIL;
    ext_attr.size.width      = w;
    ext_attr.size.height     = h;
    ext_attr.pixel_format    = OT_PIXEL_FORMAT_YVU_SEMIPLANAR_420;
    ext_attr.video_format    = OT_VIDEO_FORMAT_LINEAR;
    ext_attr.dynamic_range   = OT_DYNAMIC_RANGE_SDR8;
    ext_attr.compress_mode   = OT_COMPRESS_MODE_NONE;
    ext_attr.depth           = (td_u32)g_vi_depth;
    ext_attr.frame_rate_ctrl.src_frame_rate = -1;
    ext_attr.frame_rate_ctrl.dst_frame_rate = -1;

    ret = ss_mpi_vi_set_ext_chn_attr(pipe, VI_EXT_CHN, &ext_attr);
    if (ret != TD_SUCCESS) {
        fprintf(stderr, "set_ext_chn_attr(%d) failed (0x%x)\n", VI_EXT_CHN, ret);
        goto out_vo;
    }
    ret = ss_mpi_vi_enable_chn(pipe, VI_EXT_CHN);
    if (ret != TD_SUCCESS) {
        fprintf(stderr, "enable ext chn(%d) failed (0x%x)\n", VI_EXT_CHN, ret);
        goto out_vo;
    }
    printf("VI 扩展通道 %d 已开：%ux%u YVU_SEMIPLANAR_420 depth=%u（节点经写侧换序输出 NV12）\n",
           VI_EXT_CHN, w, h, ext_attr.depth);

    memset(&frame, 0, sizeof(frame));
    if (ss_mpi_vi_get_chn_frame(pipe, VI_EXT_CHN, &frame, 1000) == TD_SUCCESS) {
        printf("扩展通道首帧: %ux%u strd=%u phys=0x%llx\n",
               frame.video_frame.width, frame.video_frame.height,
               frame.video_frame.stride[0],
               (unsigned long long)frame.video_frame.phys_addr[0]);
        (void)ss_mpi_vi_release_chn_frame(pipe, VI_EXT_CHN, &frame);
    } else {
        printf("扩展通道首帧取不到，继续\n");
    }

    if (ring_init(&g_disp, w, h, stride, TD_FALSE) != TD_SUCCESS)
        goto out_vo;

    wfd = v4l2_open_write(dev, w, h, stride);
    if (wfd < 0)
        goto out_buf;

    /* ---- 先起写侧：v4l2loopback 的 CAPTURE STREAMON 要求 OUTPUT 侧已被认领 ---- */
    warg.pipe = pipe;
    warg.chn = VI_EXT_CHN;
    warg.wfd = wfd;
    if (pthread_create(&wtid, NULL, capture_write_thread, &warg) != 0) {
        fprintf(stderr, "pthread_create failed\n");
        goto out_buf;
    }
    writer_started = 1;

    {
        int k;

        for (k = 0; k < 100 && g_written == 0 && !g_stop; k++)
            usleep(50000);
        printf("写侧已写出 %d 帧，OpenCV 开始拉流\n", g_written);
    }

    /* ---- OpenCV 消费者：打开节点（写侧先出帧，STREAMON 才不报 EIO） ---- */
    {
        int tries;

        for (tries = 0; tries < 20 && !g_stop; tries++) {
            if (cap.open(dev, cv::CAP_V4L2))
                break;
            usleep(200000);
        }
        if (!cap.isOpened()) {
            fprintf(stderr, "OpenCV 打开 %s 失败（CAP_V4L2）\n", dev);
            goto out_buf;
        }
        /* 关键：要原始 NV12 + 手动 cvtColor。不能用默认的内部转换 ——
         * OpenCV 4.6 的 V4L2 后端对 NV12 设备内部按 NV21 语义解色度（实测 R/B 互换）。*/
        (void)cap.set(cv::CAP_PROP_CONVERT_RGB, 0);
        /* 读超时（后端支持时生效；不支持则忽略）：写侧收工后不至于卡死 */
        (void)cap.set(cv::CAP_PROP_READ_TIMEOUT_MSEC, 500);
    }
    printf("OpenCV %s 已打开 %s（CAP_V4L2，原始 NV12 + 手动 cvtColor）\n", CV_VERSION, dev);

    printf("开始：OpenCV 读回 -> 处理（HUD） -> 送 VO/HDMI（Ctrl-C 退出）...\n");
    {
        cv::Mat raw, bgr;
        td_u64 t_read = 0, t_proc = 0, t_conv = 0, t_send = 0, iv_sum = 0, prev = 0;
        td_u64 L_vi = 0, L_user = 0, L_hop = 0, L_cons = 0, L_vo = 0;
        td_u64 L_vi_max = 0, L_hop_max = 0, L_vo_max = 0;
        int L_n = 0;
        td_u64 t_start = now_us();

        while (!g_stop && (nframes == 0 || got < nframes)) {
            td_u64 ta, tb, tc, td_, te;
            frame_rec rec;
            td_bool have_rec;
            td_u64 send_pts = 0;

            ta = now_us();
            if (!cap.read(raw) || raw.empty()) {
                read_err++;
                if (read_err <= 3)
                    printf("[OpenCV] read 失败（第 %d 次）\n", read_err);
                if (read_err >= 200) {
                    printf("[OpenCV] 读失败太多（%d 次），退出\n", read_err);
                    break;
                }
                if (g_writer_done && ++idle >= 100)
                    break;
                usleep(2000);
                continue;
            }
            tb = now_us();
            idle = 0;
            got++;
            /* 手动 NV12 -> BGR（与验证过的 Python 路径一致，避免 V4L2 后端内部转换的 U/V 歧义） */
            cv::cvtColor(raw, bgr, cv::COLOR_YUV2BGR_NV12);
            if (got <= 2) {
                printf("[diag] cap.read ok #%d: raw %dx%d → BGR %dx%d ch=%d\n",
                       got, raw.cols, raw.rows, bgr.cols, bgr.rows, bgr.channels());
                fflush(stdout);
            }
            if (got == 1) {
                /* 调色诊断：BGR 原始数据落盘 + 三通道均值（供与"节点直读"对照） */
                FILE *fp = fopen("/tmp/cv_bgr_frame.bin", "wb");
                cv::Scalar m;

                if (fp) {
                    (void)fwrite(bgr.data, 1, (size_t)(bgr.total() * bgr.elemSize()), fp);
                    fclose(fp);
                }
                m = cv::mean(bgr);
                printf("[diag] BGR均值 B=%.1f G=%.1f R=%.1f; 落盘 /tmp/cv_bgr_frame.bin\n",
                       m[0], m[1], m[2]);
                fflush(stdout);
            }

            memset(&rec, 0, sizeof(rec));
            have_rec = fifo_pop(&rec);

            /* ---- 处理（示例 HUD）---- */
            {
                double fps = (tb > t_start) ? (double)got * 1000000.0 / (double)(tb - t_start) : 0;
                do_process(bgr, (td_u64)got, fps);
            }
            tc = now_us();

            /* ---- BGR -> NV12 直接写进 VB 块（-y 走 444 手工降采样）---- */
            if (g_use444)
                bgr_to_nv12_into_444(bgr, g_disp.vir[ring], g_disp.stride, g_disp.height);
            else
                bgr_to_nv12_into(bgr, g_disp.vir[ring], g_disp.stride, g_disp.height);
            td_ = now_us();

            {
                ot_video_frame_info dfi;

                ring_fill_frame(&dfi, &g_disp, ring);
                send_pts = dfi.video_frame.pts;
                ret = ss_mpi_vo_send_frame(VO_LAYER, VO_CHN, &dfi, SEND_FRAME_MS);
                if (ret != TD_SUCCESS) {
                    send_err++;
                    if (send_err <= 3)
                        printf("[显示] vo_send_frame 失败 0x%x\n", ret);
                }
            }
            te = now_us();
            if (got <= 2) {
                printf("[diag] frame #%d 全流程 ok（send ret=0x%x）\n", got, ret);
                fflush(stdout);
            }

            /* ---- 端到端分解（与 vi2vo 同口径，读回段含 OpenCV 内部转换） ---- */
            if (have_rec) {
                td_u64 vo_pts = 0;
                td_u64 l_user = (rec.write_us > rec.get_us) ? rec.write_us - rec.get_us : 0;
                td_u64 l_hop  = (tb > rec.write_us) ? tb - rec.write_us : 0;
                td_u64 l_cons = te - tb;
                td_u64 l_vo   = 0;

                if (ss_mpi_vo_get_chn_pts(VO_LAYER, VO_CHN, &vo_pts) == TD_SUCCESS &&
                    vo_pts > 0 && send_pts > vo_pts)
                    l_vo = send_pts - vo_pts;

                L_vi += rec.vi_age; L_user += l_user; L_hop += l_hop;
                L_cons += l_cons; L_vo += l_vo;
                if (rec.vi_age > L_vi_max) L_vi_max = rec.vi_age;
                if (l_hop > L_hop_max) L_hop_max = l_hop;
                if (l_vo > L_vo_max) L_vo_max = l_vo;
                L_n++;

                if (!g_quiet && L_n % 60 == 0)
                    printf("[端到端] VI管线 %.2f + 写侧 %.2f + 节点跳&读回 %.2f + 处理&转换&送VO %.2f"
                           " + 显示队列 %.2f = %.2fms (max: VI %.2f / 跳 %.2f / 队列 %.2f)\n",
                           rec.vi_age / 1000.0, l_user / 1000.0, l_hop / 1000.0, l_cons / 1000.0,
                           l_vo / 1000.0, (rec.vi_age + l_user + l_hop + l_cons + l_vo) / 1000.0,
                           L_vi_max / 1000.0, L_hop_max / 1000.0, L_vo_max / 1000.0);
            }

            if (++ring >= RING_NUM)
                ring = 0;

            /* ---- 读侧分段计时 ---- */
            t_read += tb - ta;
            t_proc += tc - tb;
            t_conv += td_ - tc;
            t_send += te - td_;
            if (prev != 0)
                iv_sum += ta - prev;
            prev = ta;

            if (!g_quiet && got % 60 == 0)
                printf("[读侧计时] OpenCV读回 %.2fms 处理%.2fms 转NV12 %.2fms 送VO %.2fms"
                       " | 帧间隔 %.2fms (n=%d)\n",
                       t_read / 1000.0 / got, t_proc / 1000.0 / got, t_conv / 1000.0 / got,
                       t_send / 1000.0 / got, iv_sum / 1000.0 / (got - 1), got);
        }

        printf("[读侧计时·总计] OpenCV读回 %.2fms 处理 %.2fms 转NV12 %.2fms 送VO %.2fms"
               " | 帧间隔 %.2fms\n",
               got ? t_read / 1000.0 / got : 0, got ? t_proc / 1000.0 / got : 0,
               got ? t_conv / 1000.0 / got : 0, got ? t_send / 1000.0 / got : 0,
               got > 1 ? iv_sum / 1000.0 / (got - 1) : 0);
        if (L_n > 0)
            printf("[端到端·平均] VI管线 %.2f + 写侧 %.2f + 节点跳&读回 %.2f + 处理&转换&送VO %.2f"
                   " + 显示队列 %.2f = %.2fms (n=%d)\n",
                   L_vi / 1000.0 / L_n, L_user / 1000.0 / L_n, L_hop / 1000.0 / L_n,
                   L_cons / 1000.0 / L_n, L_vo / 1000.0 / L_n,
                   (L_vi + L_user + L_hop + L_cons + L_vo) / 1000.0 / L_n, L_n);
    }

    g_read_done = 1;            /* 读侧结束：让写侧收工（避免写侧先停导致读侧阻塞） */

    if (cap.isOpened())
        cap.release();

    if (writer_started) {
        (void)pthread_join(wtid, NULL);
        writer_joined = 1;
    }

    printf("\n=== 结果 ===\n");
    printf("OpenCV 读回并送 VO %d 帧，读失败 %d 次，送帧失败 %d 次\n", got, read_err, send_err);
    printf("%s\n", got > 0 ? "【结论】OpenCV 消费链路已通：读节点 -> 处理 -> 送 VO -> HDMI"
                           : "【结论】没有帧送到 VO，检查上面的报错");

    if (screen_path != NULL)
        dump_screen(screen_path);

out_buf:
    g_read_done = 1;
    g_stop = 1;
    if (writer_started && !writer_joined) {
        (void)pthread_join(wtid, NULL);   /* 写侧退出后再拆 VB 块，避免踩踏 */
        writer_joined = 1;
    }
    if (cap.isOpened())
        cap.release();
    if (wfd >= 0)
        close(wfd);
    ring_deinit(&g_disp);
out_vo:
    sample_comm_vo_stop_vo(&vo_cfg);
out_vi:
    sample_comm_vi_stop_vi(&vi_cfg);
out_sys:
    sample_comm_sys_exit();
out_sdk:
    SDK_exit();
    return 0;
}