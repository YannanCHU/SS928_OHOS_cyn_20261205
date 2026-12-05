/*
 * Created by hf on 2025/6/5.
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
 * Modifications Author: yaohongtao (yht@cust.edu.cn)
 */

#include <iostream>
#include <memory>
#include <opencv2/opencv.hpp>
#include <random>
#include <vector>
using namespace cv;
using namespace std;

namespace {

enum class ive_accel_mode : int {
    DISABLED = -1,
    ENABLED = 1,
};

constexpr int PROC_PATH_BUF_SIZE = 4096;
constexpr int IMAGE_WIDTH = 1920;
constexpr int IMAGE_HEIGHT = 1080;
constexpr int THRESHOLD_VALUE = 127;
constexpr int MAX_VALUE = 255;
constexpr int BENCH_ITERATIONS = 2000;
constexpr int GRAY_MIN = 0;
constexpr int TEXT_LINE_SPAN = 15;
constexpr int TEXT_LINE_STEP = 3;
constexpr int TEXT_PIXEL_STEP = 2;
constexpr int TEXT_GRAY_VALUE = 200;
constexpr double K_TEXT_Y_RATIO = 0.9;
constexpr double K_TEXT_X_START_RATIO = 0.1;
constexpr double K_TEXT_X_END_RATIO = 0.7;

} // namespace

/** 可执行文件所在目录（不含末尾斜杠），供资源路径拼接等复用 */
std::string g_elf_dir;

static void init_elf_dir()
{
    char buf[PROC_PATH_BUF_SIZE];
    ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (n < 0) {
        g_elf_dir = ".";
        return;
    }
    buf[n] = '\0';
    std::string path(buf);
    const auto pos = path.find_last_of('/');
    g_elf_dir = (pos == std::string::npos) ? "." : path.substr(0, pos);
}

static void fill_gradient_background(uint8_t* data)
{
    for (int x = 0; x < IMAGE_WIDTH; ++x) {
        uint8_t gray_value = static_cast<uint8_t>((double)x / IMAGE_WIDTH * MAX_VALUE);
        for (int y = 0; y < IMAGE_HEIGHT; ++y) {
            data[y * IMAGE_WIDTH + x] = gray_value;
        }
    }
}

static void draw_white_rectangle(uint8_t* data)
{
    const int rect_x1 = IMAGE_WIDTH * 0.1;
    const int rect_y1 = IMAGE_HEIGHT * 0.1;
    const int rect_x2 = IMAGE_WIDTH * 0.3;
    const int rect_y2 = IMAGE_HEIGHT * 0.5;

    for (int y = rect_y1; y < rect_y2; ++y) {
        for (int x = rect_x1; x < rect_x2; ++x) {
            if (y < IMAGE_HEIGHT && x < IMAGE_WIDTH) {
                data[y * IMAGE_WIDTH + x] = MAX_VALUE;
            }
        }
    }
}

static void draw_black_circle(uint8_t* data)
{
    const int center_x = IMAGE_WIDTH * 0.7;
    const int center_y = IMAGE_HEIGHT * 0.3;
    const int radius = IMAGE_HEIGHT * 0.15;
    const int radius_sq = radius * radius;

    for (int y = center_y - radius; y < center_y + radius; ++y) {
        for (int x = center_x - radius; x < center_x + radius; ++x) {
            if (y < 0 || y >= IMAGE_HEIGHT || x < 0 || x >= IMAGE_WIDTH) {
                continue;
            }

            int dx = x - center_x;
            int dy = y - center_y;
            if (dx * dx + dy * dy > radius_sq) {
                continue;
            }

            data[y * IMAGE_WIDTH + x] = GRAY_MIN;
        }
    }
}

static void draw_text_like_strokes(uint8_t* data)
{
    const int text_y = static_cast<int>(IMAGE_HEIGHT * K_TEXT_Y_RATIO);

    for (int offset = 0; offset < TEXT_LINE_SPAN; offset += TEXT_LINE_STEP) {
        for (int x = static_cast<int>(IMAGE_WIDTH * K_TEXT_X_START_RATIO);
             x < static_cast<int>(IMAGE_WIDTH * K_TEXT_X_END_RATIO);
             x += TEXT_PIXEL_STEP) {
            if (text_y - offset >= 0 && text_y - offset < IMAGE_HEIGHT) {
                data[(text_y - offset) * IMAGE_WIDTH + x] = TEXT_GRAY_VALUE;
            }
        }
    }
}

static void add_noise_patch(uint8_t* data)
{
    const int noise_x_start = IMAGE_WIDTH * 0.6;
    const int noise_y_start = IMAGE_HEIGHT * 0.6;
    const int noise_width = IMAGE_WIDTH * 0.3;
    const int noise_height = IMAGE_HEIGHT * 0.3;

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(GRAY_MIN, MAX_VALUE);

    for (int y = noise_y_start; y < noise_y_start + noise_height; ++y) {
        for (int x = noise_x_start; x < noise_x_start + noise_width; ++x) {
            if (y < IMAGE_HEIGHT && x < IMAGE_WIDTH) {
                data[y * IMAGE_WIDTH + x] = static_cast<uint8_t>(dis(gen));
            }
        }
    }
}

void cust_stat(const char* title, double t = 0)
{
    static int counter = 0;
    static double times[2] = {0, 0}; /* 2: before and after benchmark elapsed time */
    if (t > 0) {
        times[counter++] = t;
        return;
    }
    printf("\n");
    double before = times[0];
    double after = times[1];
    double effect = before / after;
    printf("%s,加速前,%f,加速后,%f,加速比,%f\n", title, before, after, effect);
    printf("\n");
}

/**
 * @brief 生成一个包含多种元素的、对比明显的结构化灰度图像。
 * @return 返回一个包含该图像的智能指针。
 */
std::shared_ptr<cv::Mat> gen_structured_grayscale_image()
{
    auto image = std::make_shared<cv::Mat>(IMAGE_HEIGHT, IMAGE_WIDTH, CV_8UC1);
    uint8_t* data = image->data;

    fill_gradient_background(data);
    draw_white_rectangle(data);
    draw_black_circle(data);
    draw_text_like_strokes(data);
    add_noise_patch(data);

    return image;
}

bool validate_threshold_result(const Mat& original_img, const Mat& thresholded_img, const string& file_suffix)
{
    // 更新文件名以反映输入图像的类型
    string original_filename = g_elf_dir + "/structured_grayscale_input_" + file_suffix + ".png";
    string output_filename = g_elf_dir + "/binary_output_" + file_suffix + ".png";

    bool save_original_success = imwrite(original_filename, original_img);
    bool save_thresholded_success = imwrite(output_filename, thresholded_img);
    if (save_original_success && save_thresholded_success) {
        cout << "--- 结果已保存 ---" << endl;
        cout << "已将结构化灰度图保存为: " << original_filename << endl;
        cout << "已将二值化结果图保存为: " << output_filename << endl;
        cout << "原始图像尺寸: " << original_img.cols << "x" << original_img.rows << endl;
        cout << "输出图像尺寸: " << thresholded_img.cols << "x" << thresholded_img.rows << endl;
    } else {
        cerr << "错误: 图像保存失败!" << endl;
        return false;
    }

    return true;
}

void test_work(const char* hint, const string& file_suffix, int a = -1, int counter = BENCH_ITERATIONS)
{
    // 调用新的图像生成函数
    auto input = gen_structured_grayscale_image();
    Mat result(IMAGE_HEIGHT, IMAGE_WIDTH, CV_8UC1);
    spdlog::stopwatch sw;
    int c = 0;
    while (++c <= counter) {
        threshold(*input, result, THRESHOLD_VALUE, MAX_VALUE, THRESH_BINARY);
    }
    cust_stat("013_threshold_demo", sw.elapsed().count());
    CUST_LOGGER_CRITICAL("{},{}次耗时{}秒", hint, counter, sw.elapsed().count());
    validate_threshold_result(*input, result, file_suffix);
}

/**
 * @brief 程序主入口，负责调度不同的测试任务。
 */
int main()
{
    init_elf_dir();
    printf("开始 Threshold (图像二值化) 性能测试！\n\n");
    ::cust::enable(static_cast<int>(ive_accel_mode::DISABLED));
    test_work("加速前的opencv默认实现 (Threshold)", "default");
    printf("\n");
    ::cust::enable(static_cast<int>(ive_accel_mode::ENABLED));
    test_work("加速后的ive实现 (Threshold)", "ive");
    cust_stat("013_threshold_demo");
    printf("\n--- 测试完成 ---\n");

    return 0;
}