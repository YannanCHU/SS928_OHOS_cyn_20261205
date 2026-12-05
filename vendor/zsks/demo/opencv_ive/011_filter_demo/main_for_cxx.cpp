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

constexpr int IMAGE_SIZE = 512;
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
constexpr int GAUSSIAN_KERNEL_SIZE = 5;
constexpr int GRAY_MAX = 255;
constexpr int BINARY_MIN = 0;
constexpr double K_NOISE_RATIO = 0.04;
constexpr double K_GAUSSIAN_SIGMA_AUTO = 0;
constexpr int RANDOM_BINARY_MODULO = 2;

} // namespace

/** 可执行文件所在目录（不含末尾斜杠），供资源路径拼接等复用 */
std::string g_elf_dir;

static void init_elf_dir()
{
    char buf[4096];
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

// 定义图像尺寸常量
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
 * @brief 生成一个带有绘制图形和椒盐噪声的测试图像。
 * @param is_grayscale 如果为true，返回灰度图；否则返回彩色图。
 * @return 返回一个包含带噪声图像的智能指针。
 */
auto gen_noisy_test_image(bool is_grayscale) -> std::shared_ptr<cv::Mat>
{
    // 1. 生成不带噪声的原始彩色图像
    Mat colorImg = Mat::zeros(IMAGE_SIZE, IMAGE_SIZE, CV_8UC3);
    rectangle(colorImg, Point(RECT_X1, RECT_Y1), Point(RECT_X2, RECT_Y2), Scalar(0, GRAY_MAX, 0), FILLED);
    circle(colorImg, Point(CIRCLE_CENTER_X, CIRCLE_CENTER_Y), CIRCLE_RADIUS, Scalar(GRAY_MAX, 0, 0), FILLED);
    line(colorImg, Point(LINE_X1, LINE_Y1), Point(LINE_X2, LINE_Y2), Scalar(0, 0, GRAY_MAX), LINE_THICKNESS);
    putText(colorImg,
            "OpenCV",
            Point(TEXT_X, TEXT_Y),
            FONT_HERSHEY_SIMPLEX,
            K_TEXT_SCALE,
            Scalar(GRAY_MAX, GRAY_MAX, 0),
            TEXT_THICKNESS);

    // 2. 根据需要决定是处理彩色图还是灰度图
    Mat baseImage;
    if (is_grayscale) {
        cvtColor(colorImg, baseImage, COLOR_BGR2GRAY);
    } else {
        baseImage = colorImg;
    }

    // 3. 对图像添加椒盐噪声
    int noise_pixels = static_cast<int>((IMAGE_SIZE * IMAGE_SIZE) * K_NOISE_RATIO);
    for (int i = 0; i < noise_pixels; i++) {
        int x = rand() % baseImage.cols;
        int y = rand() % baseImage.rows;

        bool is_black_noise = (rand() % RANDOM_BINARY_MODULO == 0);

        if (baseImage.channels() == 1) {
            // 灰度图
            baseImage.at<uchar>(y, x) = is_black_noise ? BINARY_MIN : GRAY_MAX;
        } else {
            // 彩色图
            const Vec3b noiseColor =
                is_black_noise ? Vec3b(BINARY_MIN, BINARY_MIN, BINARY_MIN) : Vec3b(GRAY_MAX, GRAY_MAX, GRAY_MAX);
            baseImage.at<Vec3b>(y, x) = noiseColor;
        }
    }

    return std::make_shared<Mat>(baseImage);
}

/**
 * @brief 验证高斯滤波的结果，并保存噪声图和结果图。
 * @param noisy_img 带噪声的输入图像。
 * @param denoised_img 经过高斯滤波处理后的结果图像。
 * @param file_suffix 用于生成唯一文件名的后缀字符串。
 * @return 操作成功返回true。
 */
bool validate_gaussian_blur_result(const Mat& noisy_img, const Mat& denoised_img, const string& file_suffix)
{
    string noisy_filename = g_elf_dir + "/noisy_" + file_suffix + ".png";
    string denoised_filename = g_elf_dir + "/gaussian_blur_" + file_suffix + ".png";

    imwrite(noisy_filename, noisy_img);
    imwrite(denoised_filename, denoised_img);

    cout << "--- 结果已保存 ---" << endl;
    cout << "已保存噪声图: " << noisy_filename << endl;
    cout << "已保存高斯滤波结果图: " << denoised_filename << endl;
    return true;
}

/**
 * @brief 高斯滤波性能测试的核心函数。
 * @param hint 用于在日志中标识当前测试的描述性字符串。
 * @param file_suffix 传递给验证函数的文件后缀。
 * @param use_grayscale 指定测试使用灰度图还是彩色图。
 * @param counter 核心算法的执行次数。
 */
void test_work(const char* hint, const string& file_suffix, bool use_grayscale, int counter = 50)
{
    // 设置随机种子，确保每次测试生成的噪声图像都一样
    srand(0);
    auto input = gen_noisy_test_image(use_grayscale);

    Mat result(IMAGE_SIZE, IMAGE_SIZE, CV_8UC1);

    spdlog::stopwatch sw;
    int c = 0;
    while (++c <= counter) {
        GaussianBlur(*input, result, Size(GAUSSIAN_KERNEL_SIZE, GAUSSIAN_KERNEL_SIZE), K_GAUSSIAN_SIGMA_AUTO);
    }
    cust_stat("011_filter_demo", sw.elapsed().count());
    CUST_LOGGER_CRITICAL("{},{}次耗时{}秒", hint, counter, sw.elapsed().count());

    validate_gaussian_blur_result(*input, result, file_suffix);
}

int main()
{
    init_elf_dir();
    printf("开始 Gaussian Blur (高斯滤波) 性能测试！\n\n");
    printf("--- 开始测试灰度图 ---\n");
    ::cust::enable(static_cast<int>(ive_accel_mode::DISABLED));
    test_work("灰度图加速前 (Gaussian Blur)", "gray_default", true);
    printf("\n");
    ::cust::enable(static_cast<int>(ive_accel_mode::ENABLED));
    test_work("灰度图加速后 (Gaussian Blur)", "gray_ive", true);
    cust_stat("011_filter_demo");
    printf("\n--- 测试完成 ---\n\n");
    return 0;
}