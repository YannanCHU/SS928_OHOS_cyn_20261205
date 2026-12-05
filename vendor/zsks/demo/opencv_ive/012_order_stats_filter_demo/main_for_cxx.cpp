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
#include <vector>

using namespace cv;
using namespace std;

namespace {

enum class ive_accel_mode : int {
    DISABLED = -1,
    ENABLED = 1,
};

constexpr int PROC_PATH_BUF_SIZE = 4096;
constexpr int IMAGE_SIZE = 512;
constexpr int BENCH_ITERATIONS = 100;
constexpr int MEDIAN_KERNEL_SIZE = 7;
constexpr int NOISE_SALT_THRESHOLD = 10;
constexpr int NOISE_PEPPER_THRESHOLD = 245;
constexpr int GRAY_MAX = 255;
constexpr int GRAY_MIN = 0;
constexpr int RECT_X1 = 50;
constexpr int RECT_Y1 = 50;
constexpr int RECT_X2 = 200;
constexpr int RECT_Y2 = 200;
constexpr int CIRCLE_CENTER_X = 400;
constexpr int CIRCLE_CENTER_Y = 150;
constexpr int CIRCLE_RADIUS = 80;
constexpr int LINE_X1 = 300;
constexpr int LINE_Y1 = 400;
constexpr int LINE_X2 = 450;
constexpr int LINE_Y2 = 300;
constexpr int LINE_THICKNESS = 10;
constexpr int TEXT_X = 100;
constexpr int TEXT_Y = 400;
constexpr double K_TEXT_SCALE = 1.5;
constexpr int TEXT_THICKNESS = 3;
constexpr int COLOR_GREEN = 0;
constexpr int COLOR_BLUE = 0;
constexpr int COLOR_RED = 255;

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

auto gen_test_image(bool is_grayscale) -> std::shared_ptr<cv::Mat>
{
    // 1. 创建彩色图像并绘制元素
    auto colorImg = std::make_shared<cv::Mat>(IMAGE_SIZE, IMAGE_SIZE, CV_8UC3);
    rectangle(*colorImg,
              Point(RECT_X1, RECT_Y1),
              Point(RECT_X2, RECT_Y2),
              Scalar(COLOR_GREEN, GRAY_MAX, COLOR_GREEN),
              FILLED);
    circle(*colorImg,
           Point(CIRCLE_CENTER_X, CIRCLE_CENTER_Y),
           CIRCLE_RADIUS,
           Scalar(GRAY_MAX, COLOR_GREEN, COLOR_BLUE),
           FILLED);
    line(*colorImg,
         Point(LINE_X1, LINE_Y1),
         Point(LINE_X2, LINE_Y2),
         Scalar(COLOR_BLUE, COLOR_BLUE, GRAY_MAX),
         LINE_THICKNESS);
    putText(*colorImg,
            "OpenCV",
            Point(TEXT_X, TEXT_Y),
            FONT_HERSHEY_SIMPLEX,
            K_TEXT_SCALE,
            Scalar(GRAY_MAX, GRAY_MAX, COLOR_GREEN),
            TEXT_THICKNESS);

    // 2. 添加椒盐噪声
    Mat noise(IMAGE_SIZE, IMAGE_SIZE, CV_8UC1);
    randu(noise, GRAY_MIN, GRAY_MAX);
    for (int y = 0; y < IMAGE_SIZE; y++) {
        for (int x = 0; x < IMAGE_SIZE; x++) {
            uchar noise_val = noise.at<uchar>(y, x);
            if (noise_val < NOISE_SALT_THRESHOLD) {
                colorImg->at<Vec3b>(y, x) = Vec3b(GRAY_MIN, GRAY_MIN, GRAY_MIN);
            } else if (noise_val > NOISE_PEPPER_THRESHOLD) {
                colorImg->at<Vec3b>(y, x) = Vec3b(GRAY_MAX, GRAY_MAX, GRAY_MAX);
            }
        }
    }

    if (is_grayscale) {
        auto grayImg = std::make_shared<cv::Mat>();
        cvtColor(*colorImg, *grayImg, COLOR_BGR2GRAY);
        return grayImg;
    }

    return colorImg;
}

bool validate_median_blur_result(const Mat& original_img, const Mat& result_img, const string& file_suffix)
{
    // 构造文件名并保存
    string original_filename = g_elf_dir + "/original_" + file_suffix + ".png";
    string median_filename = g_elf_dir + "/median_blur_" + file_suffix + ".png";

    imwrite(original_filename, original_img);
    imwrite(median_filename, result_img);

    cout << "--- 结果已保存 ---" << endl;
    cout << "已保存原始图: " << original_filename << endl;
    cout << "已保存中值滤波结果图: " << median_filename << endl;
    return true;
}

void test_work(const char* hint, const string& file_suffix, bool use_grayscale, int counter = BENCH_ITERATIONS)
{
    auto input = gen_test_image(use_grayscale);
    int width = input->cols;
    int height = input->rows;
    // 这个Mat用来接收计时循环中最后一次的计算结果
    Mat result(height, width, CV_8UC1);

    spdlog::stopwatch sw;
    int c = 0;
    while (++c <= counter) {
        medianBlur(*input, result, MEDIAN_KERNEL_SIZE);
    }
    cust_stat("012_order_stats_filter_demo", sw.elapsed().count());
    CUST_LOGGER_CRITICAL("{},{}次耗时{}秒", hint, counter, sw.elapsed().count());

    // 将原始输入和最后一次的结果传递给验证函数进行保存
    validate_median_blur_result(*input, result, file_suffix);
}

int main()
{
    init_elf_dir();
    printf("开始 Median Blur (中值滤波)369 性能测试！\n\n");

    // --- 测试灰度图 ---
    printf("--- 开始测试灰度图 ---\n");
    ::cust::enable(static_cast<int>(ive_accel_mode::DISABLED));
    test_work("灰度图加速前 (Median Blur)", "gray_default", true);
    printf("\n");
    ::cust::enable(static_cast<int>(ive_accel_mode::ENABLED));
    test_work("灰度图加速后 (Median Blur)", "gray_ive", true);
    cust_stat("012_order_stats_filter_demo");
    printf("\n--- 测试完成 ---\n\n");

    return 0;
}