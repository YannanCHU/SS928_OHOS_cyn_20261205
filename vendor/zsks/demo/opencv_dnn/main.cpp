/*
 * Copyright (c) 2025 Zhongshan Kuangshi Microelectronics Technology Co., Ltd.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 * Contact Information
 * Author: yaohongtao
 * Phone: +86-18604465633
 * Email: yht@cust.edu.cn
 */

#include "host_uvc.h"
#include "media_vdec.h"
#include <atomic>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstring>
#include <functional>
#include <iostream>
#include <opencv2/opencv.hpp>
#include <sys/select.h>
#include <unistd.h>
#include <utility>

using namespace cv;
using namespace std;
using namespace std::chrono;

struct camera_params {
    VideoCapture *cap;
    int width;
    int height;
    int fps;
    const char *type_name;
    int *retry_count;
};

struct app_config {
    int width;
    int height;
    int fps;
    const char *type_name;
};

struct performance_data {
    int frame_count;
    double elapsed_sec;
    double total_frame_time;
    double total_detect_time;
    double total_encode_time;
    const vector<float> *frame_times;
};

struct processing_state {
    int retry_count = 0;
    bool device_reconnected = false;
    int empty_frame_count = 0;
    Mat frame;
    Mat yuv_frame;
    vector<uchar> mjpeg_buffer;
    vector<int> mjpeg_params;
    ot_size pic_size;
    int frame_count = 0;
    vector<Rect> last_detected_faces;
    vector<float> last_confidence_scores;
    high_resolution_clock::time_point last_time;
    int fps_frame_count = 0;
    vector<float> frame_times;
    double total_frame_time = 0;
    double total_detect_time = 0;
    double total_encode_time = 0;
};

static void print_performance_stats(const performance_data &data);
static bool handle_empty_frame(camera_params &cam_params, processing_state &state);
static bool reinitialize_media_pipeline(const char *type_name, int width, int height);

namespace {
    enum class ive_accel_mode : int {
        DISABLED = -1,
        ENABLED = 1,
    };

    enum class face_det_field : int {
        X = 0,
        Y = 1,
        WIDTH = 2,
        HEIGHT = 3,
        SCORE = 4,
    };

    constexpr int CAMERA_DEVICE_INDEX = 0;
    constexpr int DEFAULT_FPS = 30;
    constexpr int CAPTURE_BUFFER_SIZE = 4;
    constexpr int CPU_THREAD_COUNT = 4;
    constexpr int MAX_RECONNECT_RETRIES = 3;
    constexpr int MAX_EMPTY_FRAMES = 10;
    constexpr int DETECT_INTERVAL_FRAMES = 5;
    constexpr int MIN_FACE_SIZE_PX = 50;
    constexpr int JPEG_QUALITY = 90;
    constexpr int SCORE_TEXT_BUF_SIZE = 20;
    constexpr int FPS_STAT_WINDOW_SIZE = 100;
    constexpr int FACE_DET_INPUT_WIDTH = 256;
    constexpr int FACE_DET_INPUT_HEIGHT = 144;
    constexpr int FACE_DET_TOP_K = 100;
    constexpr int YUV420_BUFFER_RATIO_NUM = 3;
    constexpr int YUV420_BUFFER_RATIO_DEN = 2;
    constexpr int RECT_LINE_THICKNESS = 2;
    constexpr int TEXT_LINE_THICKNESS = 1;
    constexpr int TEXT_Y_OFFSET = 5;
    constexpr int STDIN_READ_BUF_SIZE = 64;
    constexpr int RECONNECT_SLEEP_SEC = 1;
    constexpr int COLOR_CHANNEL_MAX = 255;
    constexpr int ESC_KEY_CODE = 27;
    constexpr float FACE_DET_SCORE_THRESHOLD = 0.6f;
    constexpr float FACE_DET_NMS_THRESHOLD = 0.7f;
    constexpr double SCORE_PERCENT_DIVISOR = 100.0;
    constexpr double FPS_PRINT_INTERVAL_SEC = 1.0;
    constexpr double MS_PER_SECOND = 1000.0;
    constexpr double TEXT_FONT_SCALE = 0.5;

    const Scalar FACE_BOX_COLOR(0, COLOR_CHANNEL_MAX, 0);
} // namespace

td_bool g_uvcExit = TD_FALSE;

class ScopeGuard {
public:
    explicit ScopeGuard(std::function<void()> fn) : fn_(std::move(fn)) {}
    ScopeGuard(const ScopeGuard &) = delete;
    ScopeGuard &operator=(const ScopeGuard &) = delete;
    ScopeGuard(ScopeGuard &&other) noexcept : fn_(std::move(other.fn_)), active_(other.active_)
    {
        other.active_ = false;
    }
    ~ScopeGuard()
    {
        if (active_ && fn_) {
            fn_();
        }
    }
    void dismiss() { active_ = false; }

private:
    std::function<void()> fn_;
    bool active_ = true;
};

class MemoryManager {
public:
    static void optimize_memory()
    {
        cv::setUseOptimized(true);
        cv::setNumThreads(CPU_THREAD_COUNT);
    }
};

static void sample_uvc_exit_signal_handler(int signal)
{
    printf("收到退出信号，准备退出...\n");
    g_uvcExit = TD_TRUE;
}

static bool should_exit_from_stdin()
{
    fd_set rfds;
    FD_ZERO(&rfds);
    FD_SET(STDIN_FILENO, &rfds);

    timeval tv;
    tv.tv_sec = 0;
    tv.tv_usec = 0;

    int ret = select(STDIN_FILENO + 1, &rfds, nullptr, nullptr, &tv);
    if (ret <= 0) {
        return false;
    }
    if (!FD_ISSET(STDIN_FILENO, &rfds)) {
        return false;
    }

    char buf[STDIN_READ_BUF_SIZE];
    ssize_t n = read(STDIN_FILENO, buf, sizeof(buf));
    if (n <= 0) {
        return false;
    }

    for (ssize_t i = 0; i < n; ++i) {
        const unsigned char c = static_cast<unsigned char>(buf[i]);
        if (c == '\n' || c == '\r' || c == ESC_KEY_CODE || c == 'q' || c == 'Q') {
            return true;
        }
    }
    return false;
}

static void register_exit_signal_handlers()
{
    struct sigaction sig_exit;
    sig_exit.sa_handler = sample_uvc_exit_signal_handler;
    sig_exit.sa_flags = 0;
    sigemptyset(&sig_exit.sa_mask);
    sigaction(SIGINT, &sig_exit, nullptr);
    sigaction(SIGTERM, &sig_exit, nullptr);
}

static bool configure_camera(VideoCapture &cap, int &width, int &height, int fps, const char *type_name)
{
    cap.set(CAP_PROP_FRAME_WIDTH, width);
    cap.set(CAP_PROP_FRAME_HEIGHT, height);
    cap.set(CAP_PROP_FPS, fps);
    cap.set(CAP_PROP_BUFFERSIZE, CAPTURE_BUFFER_SIZE);

    if (strcmp(type_name, "MJPEG") == 0) {
        cap.set(CAP_PROP_FOURCC, VideoWriter::fourcc('M', 'J', 'P', 'G'));
    } else if (strcmp(type_name, "YUYV") == 0) {
        cap.set(CAP_PROP_FOURCC, VideoWriter::fourcc('Y', 'U', 'Y', 'V'));
    } else {
        std::cerr << "只支持 YUYV 或 MJPEG 格式，请用 -fYUYV 或 -fMJPEG 参数启动！" << std::endl;
        return false;
    }

    int actual_width = cap.get(CAP_PROP_FRAME_WIDTH);
    int actual_height = cap.get(CAP_PROP_FRAME_HEIGHT);
    double actual_fps = cap.get(CAP_PROP_FPS);

    printf("Requested resolution: %dx%d @ %d fps\n", width, height, fps);
    printf("Actual resolution: %dx%d @ %.2f fps\n", actual_width, actual_height, actual_fps);
    printf("Using format: %s\n", type_name);

    if (actual_width != width || actual_height != height) {
        printf("Warning: Camera does not support requested resolution, using actual resolution\n");
        width = actual_width;
        height = actual_height;
    }

    return true;
}

static Ptr<FaceDetectorYN> create_face_detector()
{
    const string model_path = "./onnx/face_detection_yunet_2023mar.onnx";
    return FaceDetectorYN::create(model_path, "", Size(FACE_DET_INPUT_WIDTH, FACE_DET_INPUT_HEIGHT),
        FACE_DET_SCORE_THRESHOLD, FACE_DET_NMS_THRESHOLD, FACE_DET_TOP_K);
}

static bool reconnect_camera(camera_params &params)
{
    printf("Attempting to reconnect camera (attempt %d/%d)...\n", *params.retry_count + 1, MAX_RECONNECT_RETRIES);
    params.cap->release();
    sleep(RECONNECT_SLEEP_SEC);

    params.cap->open(CAMERA_DEVICE_INDEX, cv::CAP_V4L2);
    if (!params.cap->isOpened()) {
        (*params.retry_count)++;
        printf("Retry %d/%d failed\n", *params.retry_count, MAX_RECONNECT_RETRIES);
        return false;
    }

    params.cap->set(CAP_PROP_FRAME_WIDTH, params.width);
    params.cap->set(CAP_PROP_FRAME_HEIGHT, params.height);
    params.cap->set(CAP_PROP_FPS, params.fps);
    params.cap->set(CAP_PROP_BUFFERSIZE, CAPTURE_BUFFER_SIZE);
    if (strcmp(params.type_name, "MJPEG") == 0) {
        params.cap->set(CAP_PROP_FOURCC, VideoWriter::fourcc('M', 'J', 'P', 'G'));
    } else {
        params.cap->set(CAP_PROP_FOURCC, VideoWriter::fourcc('Y', 'U', 'Y', 'V'));
    }

    int actual_width = params.cap->get(CAP_PROP_FRAME_WIDTH);
    int actual_height = params.cap->get(CAP_PROP_FRAME_HEIGHT);
    double actual_fps = params.cap->get(CAP_PROP_FPS);

    printf("Camera reconnected successfully\n");
    printf("New resolution: %dx%d @ %.2f fps\n", actual_width, actual_height, actual_fps);

    params.width = actual_width;
    params.height = actual_height;
    *params.retry_count = 0;
    return true;
}

static double detect_faces(const Mat &frame, const Ptr<FaceDetectorYN> &detector,
    vector<Rect> &detected_faces, vector<float> &confidence_scores)
{
    auto detect_start = high_resolution_clock::now();

    Mat small_frame;
    resize(frame, small_frame, Size(FACE_DET_INPUT_WIDTH, FACE_DET_INPUT_HEIGHT), 0, 0, INTER_NEAREST);

    Mat faces;
    detector->detect(small_frame, faces);

    detected_faces.clear();
    confidence_scores.clear();

    if (faces.rows > 0) {
        float scale_x = static_cast<float>(frame.cols) / small_frame.cols;
        float scale_y = static_cast<float>(frame.rows) / small_frame.rows;

        for (int i = 0; i < faces.rows; ++i) {
            int x = static_cast<int>(faces.at<float>(i, static_cast<int>(face_det_field::X)) * scale_x);
            int y = static_cast<int>(faces.at<float>(i, static_cast<int>(face_det_field::Y)) * scale_y);
            int w = static_cast<int>(faces.at<float>(i, static_cast<int>(face_det_field::WIDTH)) * scale_x);
            int h = static_cast<int>(faces.at<float>(i, static_cast<int>(face_det_field::HEIGHT)) * scale_y);
            float score = faces.at<float>(i, static_cast<int>(face_det_field::SCORE));

            if (w >= MIN_FACE_SIZE_PX && h >= MIN_FACE_SIZE_PX) {
                detected_faces.emplace_back(x, y, w, h);
                confidence_scores.push_back(score);
            }
        }
    }

    auto detect_end = high_resolution_clock::now();
    return duration<double>(detect_end - detect_start).count();
}

static void draw_face_boxes(Mat &frame, const vector<Rect> &faces, const vector<float> &scores)
{
    for (size_t i = 0; i < faces.size(); ++i) {
        rectangle(frame, faces[i], FACE_BOX_COLOR, RECT_LINE_THICKNESS);
        char score_text[SCORE_TEXT_BUF_SIZE];
        int ret = snprintf(score_text, sizeof(score_text),
                           "Conf: %.2f", scores[i] / SCORE_PERCENT_DIVISOR);
        if (ret < 0) {
            printf("[func]:%s [line]:%d [info]:snprintf failed\n", __FUNCTION__, __LINE__);
            break;
        }
        putText(frame, score_text, Point(faces[i].x, faces[i].y - TEXT_Y_OFFSET),
                FONT_HERSHEY_SIMPLEX, TEXT_FONT_SCALE, FACE_BOX_COLOR, TEXT_LINE_THICKNESS);
    }
}

static void sync_pic_size_from_frame(const Mat &frame, processing_state &state, const char *type_name)
{
    if (frame.cols != static_cast<int>(state.pic_size.width) ||
        frame.rows != static_cast<int>(state.pic_size.height)) {
        state.pic_size.width = static_cast<td_u32>(frame.cols);
        state.pic_size.height = static_cast<td_u32>(frame.rows);
        if (strcmp(type_name, "YUYV") == 0) {
            state.yuv_frame.create(frame.rows, frame.cols, CV_8UC2);
        }
    }
}

static double encode_and_send_frame(Mat &frame, const char *type_name, processing_state &state)
{
    auto encode_start = high_resolution_clock::now();
    int ret = 0;

    sync_pic_size_from_frame(frame, state, type_name);

    if (strcmp(type_name, "MJPEG") == 0) {
        imencode(".jpg", frame, state.mjpeg_buffer, state.mjpeg_params);
        ret = sample_uvc_media_send_data(state.mjpeg_buffer.data(), state.mjpeg_buffer.size(),
            frame.cols, &state.pic_size, "MJPEG");
    } else {
        cv::cvtColor(frame, state.yuv_frame, cv::COLOR_BGR2YUV_YUY2);
        ret = sample_uvc_media_send_data(state.yuv_frame.data, state.yuv_frame.total() * state.yuv_frame.elemSize(),
            state.yuv_frame.step, &state.pic_size, "YUYV");
    }

    auto encode_end = high_resolution_clock::now();

    if (ret != 0) {
        ret = -errno;
        std::cerr << "write error: " << strerror(-ret) << std::endl;
    }

    return duration<double>(encode_end - encode_start).count();
}

static void update_performance_stats(double frame_time, double detect_time, double encode_time, processing_state &state)
{
    state.fps_frame_count++;
    state.total_frame_time += frame_time;
    state.total_detect_time += detect_time;
    state.total_encode_time += encode_time;

    if (state.frame_times.size() >= FPS_STAT_WINDOW_SIZE) {
        state.frame_times.erase(state.frame_times.begin());
    }
    state.frame_times.push_back(static_cast<float>(frame_time));

    auto current_time = high_resolution_clock::now();
    duration<double> total_elapsed = current_time - state.last_time;
    if (total_elapsed.count() >= FPS_PRINT_INTERVAL_SEC) {
        performance_data perf_data = {
            state.fps_frame_count,
            total_elapsed.count(),
            state.total_frame_time,
            state.total_detect_time,
            state.total_encode_time,
            &state.frame_times
        };
        print_performance_stats(perf_data);

        state.last_time = current_time;
        state.fps_frame_count = 0;
        state.total_frame_time = 0;
        state.total_detect_time = 0;
        state.total_encode_time = 0;
    }
}

static void print_performance_stats(const performance_data &data)
{
    double current_fps = data.frame_count / data.elapsed_sec;

    double avg_frame_time = 0;
    for (float t : *data.frame_times) {
        avg_frame_time += t;
    }
    if (!data.frame_times->empty()) {
        avg_frame_time /= data.frame_times->size();
    }

    double avg_detect_time = data.total_detect_time / data.frame_count;
    double avg_encode_time = data.total_encode_time / data.frame_count;

    printf("\rFPS: %.2f | Frame: %.0f ms | Detect: %.2f ms | Encode: %.2f ms      ",
           current_fps, avg_frame_time * MS_PER_SECOND,
           avg_detect_time * MS_PER_SECOND, avg_encode_time * MS_PER_SECOND);
    fflush(stdout);
}

static void init_processing_state(processing_state &state, const char *type_name, int width, int height)
{
    state.mjpeg_buffer.reserve(width * height * YUV420_BUFFER_RATIO_NUM / YUV420_BUFFER_RATIO_DEN);
    state.mjpeg_params = {IMWRITE_JPEG_QUALITY, JPEG_QUALITY, IMWRITE_JPEG_OPTIMIZE, 1, IMWRITE_JPEG_PROGRESSIVE, 0};
    state.pic_size.width = static_cast<td_u32>(width);
    state.pic_size.height = static_cast<td_u32>(height);
    if (strcmp(type_name, "YUYV") == 0) {
        state.yuv_frame.create(height, width, CV_8UC2);
    }
    state.frame_times.reserve(FPS_STAT_WINDOW_SIZE);
    state.last_time = high_resolution_clock::now();
}

static int run_processing_loop(VideoCapture &cap, app_config &config, const Ptr<FaceDetectorYN> &detector)
{
    processing_state state;
    camera_params cam_params = {&cap, config.width, config.height, config.fps, config.type_name, &state.retry_count};
    init_processing_state(state, config.type_name, config.width, config.height);

    while (!g_uvcExit) {
        auto frame_start = high_resolution_clock::now();

        if (should_exit_from_stdin()) {
            g_uvcExit = TD_TRUE;
            break;
        }
        cap >> state.frame;

        if (state.frame.empty()) {
            if (!handle_empty_frame(cam_params, state)) {
                continue;
            }
            break;
        }

        state.empty_frame_count = 0;
        state.retry_count = 0;

        if (state.device_reconnected) {
            config.width = cam_params.width;
            config.height = cam_params.height;
            init_processing_state(state, config.type_name, config.width, config.height);
            if (!reinitialize_media_pipeline(config.type_name, config.width, config.height)) {
                g_uvcExit = TD_TRUE;
                break;
            }
            state.device_reconnected = false;
        }

        double detect_time = 0;
        state.frame_count++;
        bool is_detect_frame = (state.frame_count % DETECT_INTERVAL_FRAMES == 0);
        if (is_detect_frame) {
            detect_time = detect_faces(state.frame, detector, state.last_detected_faces, state.last_confidence_scores);
        }

        draw_face_boxes(state.frame, state.last_detected_faces, state.last_confidence_scores);

        double encode_time = encode_and_send_frame(state.frame, config.type_name, state);

        auto frame_end = high_resolution_clock::now();
        double frame_time = duration<double>(frame_end - frame_start).count();

        update_performance_stats(frame_time, detect_time, encode_time, state);
    }

    return 0;
}

static bool handle_empty_frame(camera_params &cam_params, processing_state &state)
{
    state.empty_frame_count++;
    printf("Empty frame %d/%d, attempting to reconnect...\n", state.empty_frame_count, MAX_EMPTY_FRAMES);

    if (state.empty_frame_count < MAX_EMPTY_FRAMES) {
        return false;
    }

    if (*cam_params.retry_count >= MAX_RECONNECT_RETRIES) {
        printf("Failed to reconnect after %d attempts\n", MAX_RECONNECT_RETRIES);
        g_uvcExit = TD_TRUE;
        return true;
    }

    if (reconnect_camera(cam_params)) {
        state.empty_frame_count = 0;
        state.device_reconnected = true;
    }
    return false;
}

static bool reinitialize_media_pipeline(const char *type_name, int width, int height)
{
    printf("Reinitializing media pipeline...\n");
    sample_uvc_media_stop_receive_data();
    sample_uvc_media_exit();
    if (sample_uvc_media_init(type_name, width, height) != TD_SUCCESS) {
        std::cerr << "media reinit failed!" << std::endl;
        return false;
    }
    return true;
}

static int run_app(int argc, char **argv)
{
    ::cust::enable(static_cast<int>(ive_accel_mode::DISABLED));
    printf("IVE硬件加速已禁用（使用CPU模式）\n");
    MemoryManager::optimize_memory();
    register_exit_signal_handlers();

    uvc_ctrl_info ctrl_info = {0};
    int ret = sample_host_uvc(argc, argv, &ctrl_info);
    if (ret != TD_SUCCESS) {
        return TD_FAILURE;
    }

    VideoCapture cap(CAMERA_DEVICE_INDEX, cv::CAP_V4L2);
    if (!cap.isOpened()) {
        printf("Error: Failed to open camera device!\n");
        return -1;
    }
    ScopeGuard cap_guard([&cap] { cap.release(); });

    int width = ctrl_info.width;
    int height = ctrl_info.height;
    int fps = DEFAULT_FPS;
    const char *type_name = sample_uvc_v4l2_format_name(ctrl_info.pixelformat);

    if (!configure_camera(cap, width, height, fps, type_name)) {
        return -1;
    }
    app_config config = {width, height, fps, type_name};
    Ptr<FaceDetectorYN> detector = create_face_detector();
    if (!detector) {
        printf("Error: Failed to create face detector\n");
        return -1;
    }

    if (sample_uvc_media_init(type_name, width, height) != TD_SUCCESS) {
        std::cerr << "media start failed!" << std::endl;
        return -1;
    }
    ScopeGuard media_guard([] {
        sample_uvc_media_stop_receive_data();
        sample_uvc_media_exit();
    });

    return run_processing_loop(cap, config, detector);
}

int main(int argc, char **argv)
{
    return run_app(argc, argv);
}
