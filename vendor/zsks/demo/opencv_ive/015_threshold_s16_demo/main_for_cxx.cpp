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
constexpr int IMAGE_WIDTH = 1920;
constexpr int IMAGE_HEIGHT = 1080;
constexpr double MIN_VAL = 0;
constexpr double MAX_VAL = 255;
constexpr int NORM_MIN = 0;
constexpr int NORM_MAX = 255;
constexpr int BENCH_ITERATIONS = 100;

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

auto gen_structured_s16_image()
{
    auto s16Image = std::make_shared<cv::Mat>(IMAGE_HEIGHT, IMAGE_WIDTH, CV_16S);
    s16Image->setTo(cv::Scalar(MAX_VAL));

    return s16Image;
}

void printPixelValues(const cv::Mat& s16_input, const cv::Mat& u8_output)
{
    // 检查 s16_input 矩阵
    if (!s16_input.empty() && s16_input.rows > 0 && s16_input.cols > 0) {
        // 获取 s16_input (0,0) 位置的像素值
        short s16_value = s16_input.at<short>(0, 0);
        cout << "s16_input pixel at (0,0): " << s16_value << endl;
    } else {
        cout << "s16_input matrix is empty or has no data" << endl;
    }

    // 检查 u8_output 矩阵
    if (!u8_output.empty() && u8_output.rows > 0 && u8_output.cols > 0) {
        // 获取 u8_output (0,0) 位置的像素值
        uchar u8_value = u8_output.at<uchar>(0, 0);
        std::cout << "u8_output pixel at (0,0): " << static_cast<int>(u8_value) << std::endl;
    } else {
        std::cout << "u8_output matrix is empty or has no data" << std::endl;
    }
}

/**
 * @brief 验证S16到U8转换的结果，并保存输入和输出图像。
 * @param s16_input 原始的S16格式输入图像。
 * @param u8_output 转换后生成的U8格式图像。
 * @param file_suffix 用于生成唯一文件名的后缀字符串。
 * @return 操作成功返回true。
 */
bool validate_conversion_result(const Mat& s16_input, const Mat& u8_output, const string& file_suffix)
{
    // S16图像不能直接保存为常见的PNG/JPG格式来正确显示负值。
    // 我们需要先将其归一化到0-255范围，生成一个“可视化版本”的灰度图来保存。
    Mat s16_viewable;
    printPixelValues(s16_input, u8_output);

    normalize(s16_input, s16_viewable, NORM_MIN, NORM_MAX, NORM_MINMAX, CV_8U);

    string s16_filename = g_elf_dir + "/structured_s16_input_" + file_suffix + ".png";
    string u8_filename = g_elf_dir + "/converted_u8_output_" + file_suffix + ".png";

    cout << "--- 结果已保存 ---" << endl;
    bool save_s16_success = imwrite(s16_filename, s16_viewable);
    bool save_u8_success = imwrite(u8_filename, u8_output);
    if (save_s16_success && save_u8_success) {
        cout << "--- 结果已保存 ---" << endl;
        cout << "已将S16输入图(可视化版)保存为: " << s16_filename << endl;
        cout << "已将转换后的U8输出图保存为: " << u8_filename << endl;
    } else {
        cerr << "错误: 图像保存失败!" << endl;
        return false;
    }

    return true;
}

/**
 * @brief S16转U8性能测试的核心函数。
 * @param hint 用于在日志中标识当前测试的描述性字符串。
 * @param file_suffix 传递给验证函数的文件后缀。
 * @param counter 核心算法的执行次数。
 */
void test_work(const char* hint, const string& file_suffix, int counter = BENCH_ITERATIONS)
{
    auto input = gen_structured_s16_image();

    Mat result(IMAGE_HEIGHT, IMAGE_WIDTH, CV_8UC1);

    spdlog::stopwatch sw;
    int c = 0;

    while (++c <= counter) {
        // --- 核心计算逻辑：S16转U8的完整流程 ---
        cv::threshold_s16(*input, result, MIN_VAL, MAX_VAL);
        // --- 核心计算逻辑结束 ---
    }
    cust_stat("015_threshold_s16_demo", sw.elapsed().count());
    CUST_LOGGER_CRITICAL("{},{}次耗时{}秒", hint, counter, sw.elapsed().count());

    validate_conversion_result(*input, result, file_suffix);
}

/**
 * @brief 程序主入口，负责调度不同的测试任务。
 */
int main()
{
    init_elf_dir();
    printf("开始 S16 to U8 转换性能测试！\n\n");
    ::cust::enable(static_cast<int>(ive_accel_mode::DISABLED));
    test_work("加速前的opencv默认实现 (S16toU8)", "default");
    printf("\n");
    ::cust::enable(static_cast<int>(ive_accel_mode::ENABLED));
    test_work("加速后的ive实现 (S16toU8)", "ive");
    cust_stat("015_threshold_s16_demo");
    printf("\n--- 测试完成 ---\n");

    return 0;
}