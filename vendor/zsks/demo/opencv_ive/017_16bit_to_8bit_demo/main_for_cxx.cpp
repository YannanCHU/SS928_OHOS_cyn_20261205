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
constexpr double SCALE_FACTOR = 255.0 / 65535.0;
constexpr int K_U16_MAX = 65535;
constexpr int K_U16_MID = 32767;
constexpr int K_U16_MIN = 0;
constexpr int BENCH_ITERATIONS = 100;
constexpr int IMAGE_QUARTER_DIV = 4;
constexpr int IMAGE_HALF_DIV = 2;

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
/**
 * @brief 生成一个结构化的、便于观察的U16图像。
 * 图像包含一个完整的0-65535渐变和几个关键值色块。
 * @return 返回一个包含该U16图像的智能指针。
 */
auto gen_structured_u16_image() -> std::shared_ptr<cv::Mat>
{
    auto u16Image = std::make_shared<cv::Mat>(IMAGE_HEIGHT, IMAGE_WIDTH, CV_16UC1);

    // 1. 创建一个从0到65535的水平渐变
    for (int x = 0; x < u16Image->cols; ++x) {
        ushort value = static_cast<ushort>((double) x / (u16Image->cols - 1) * K_U16_MAX);
        u16Image->col(x).setTo(Scalar(value));
    }

    // 2. 在顶部绘制几个关键值的纯色块，用于精确验证
    // 纯黑 (0)
    (*u16Image)(Rect(0, 0, IMAGE_WIDTH / IMAGE_QUARTER_DIV,
        IMAGE_HEIGHT / IMAGE_QUARTER_DIV)).setTo(Scalar(K_U16_MIN));
    // 中灰色 (32767)
    (*u16Image)(Rect(IMAGE_WIDTH / IMAGE_QUARTER_DIV, 0, IMAGE_WIDTH / IMAGE_QUARTER_DIV,
        IMAGE_HEIGHT / IMAGE_QUARTER_DIV)).setTo(Scalar(K_U16_MID));
    // 纯白 (65535)
    (*u16Image)(Rect(IMAGE_WIDTH / IMAGE_HALF_DIV, 0, IMAGE_WIDTH / IMAGE_QUARTER_DIV,
        IMAGE_HEIGHT / IMAGE_QUARTER_DIV)).setTo(Scalar(K_U16_MAX));

    return u16Image;
}

/**
 * @brief 验证U16到U8转换的结果，并保存输入和输出图像。
 * @param u16_input 原始的U16格式输入图像。
 * @param u8_output 转换后生成的U8格式图像。
 * @param file_suffix 用于生成唯一文件名的后缀字符串。
 * @return 操作成功返回true。
 */
bool validate_conversion_result(const Mat& u8_output, const string& file_suffix)
{
    string u8_filename = g_elf_dir + "/linear_converted_u8_output_" + file_suffix + ".png";

    bool save_u8_success = imwrite(u8_filename, u8_output);
    if (save_u8_success) {
        cout << "--- 结果已保存 ---" << endl;
        cout << "已将转换后的U8输出图保存为: " << u8_filename << endl;
    } else {
        cerr << "错误: 图像保存失败!" << endl;
        return false;
    }

    return true;
}

/**
 * @brief U16转U8线性转换性能测试的核心函数。
 * @param hint 用于在日志中标识当前测试的描述性字符串。
 * @param file_suffix 传递给验证函数的文件后缀。
 * @param counter 核心算法的执行次数。
 */
void test_work(const char* hint, const string& file_suffix, int counter = BENCH_ITERATIONS)
{
    auto input = gen_structured_u16_image();

    Mat result(IMAGE_HEIGHT, IMAGE_WIDTH, CV_8UC1);

    spdlog::stopwatch sw;
    int c = 0;
    while (++c <= counter) {
        // --- 核心计算逻辑：U16转U8线性缩放 ---
        input->convertTo(result, CV_8U, SCALE_FACTOR);
    }
    cust_stat("017_16bit_to_8bit_demo", sw.elapsed().count());
    CUST_LOGGER_CRITICAL("{},{}次耗时{}秒", hint, counter, sw.elapsed().count());
    validate_conversion_result(result, file_suffix);
}

/**
 * @brief 程序主入口，负责调度不同的测试任务。
 */
int main()
{
    init_elf_dir();
    printf("开始 U16 to U8 线性转换性能测试！\n\n");
    ::cust::enable(static_cast<int>(ive_accel_mode::DISABLED));
    test_work("加速前的opencv默认实现 (U16toU8 Linear)", "default");
    printf("\n");
    ::cust::enable(static_cast<int>(ive_accel_mode::ENABLED));
    test_work("加速后的ive实现 (U16toU8 Linear)", "ive");
    cust_stat("017_16bit_to_8bit_demo");
    printf("\n--- 测试完成 ---\n");

    return 0;
}