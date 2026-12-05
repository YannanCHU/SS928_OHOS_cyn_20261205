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
constexpr int IMAGE_WIDTH = 512;
constexpr int IMAGE_HEIGHT = 512;
constexpr double ALPHA = 1;
constexpr double BETA = 1;
constexpr double GAMMA = 0.0;
constexpr int GRAY_MIN = 0;
constexpr int GRADIENT_MAX = 127;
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
/**
 * @brief 生成两张结构化的、便于观察的彩色渐变图像。
 * @param image1 用于存储垂直红色渐变图的Mat对象。
 * @param image2 用于存储水平绿色渐变图的Mat对象。
 */
void gen_structured_images(Mat& image1, Mat& image2)
{
    image1.create(IMAGE_HEIGHT, IMAGE_WIDTH, CV_8UC1); // 单通道
    image2.create(IMAGE_HEIGHT, IMAGE_WIDTH, CV_8UC1); // 单通道
    image1.setTo(GRAY_MIN);
    image2.setTo(GRAY_MIN);

    // 1. 纵向红色渐变 → 现在只是 0~127 的灰度渐变
    for (int y = 0; y < image1.rows; ++y) {
        uchar v = static_cast<uchar>(y * GRADIENT_MAX / (image1.rows - 1));
        image1.row(y).setTo(v);
    }

    // 2. 横向绿色渐变 → 同样变成 0~127 的灰度渐变
    for (int x = 0; x < image2.cols; ++x) {
        uchar v = static_cast<uchar>(x * GRADIENT_MAX / (image2.cols - 1));
        image2.col(x).setTo(v);
    }
}

/**
 * @brief 验证addWeighted操作的结果，并保存所有输入和输出图像。
 * @param input1 原始输入图像1。
 * @param input2 原始输入图像2。
 * @param result 加权和处理后的结果图像。
 * @param file_suffix 用于生成唯一文件名的后缀字符串。
 * @return 操作成功返回true。
 */
bool validate_addWeighted_result(const Mat& input1, const Mat& input2, const Mat& result, const string& file_suffix)
{
    string input1_filename = g_elf_dir + "/input_image1_" + file_suffix + ".png";
    string input2_filename = g_elf_dir + "/input_image2_" + file_suffix + ".png";
    string output_filename = g_elf_dir + "/addWeighted_output_" + file_suffix + ".png";

    bool save1_success = imwrite(input1_filename, input1);
    bool save2_success = imwrite(input2_filename, input2);
    bool save_output_success = imwrite(output_filename, result);
    if (save1_success && save2_success && save_output_success) {
        cout << "--- 结果已保存 ---" << endl;
        cout << "已将输入图1保存为: " << input1_filename << endl;
        cout << "已将输入图2保存为: " << input2_filename << endl;
        cout << "已将加权和结果图保存为: " << output_filename << endl;
    } else {
        cerr << "错误: 图像保存失败!" << endl;
        return false;
    }

    return true;
}

/**
 * @brief addWeighted性能测试的核心函数。
 * @param hint 用于在日志中标识当前测试的描述性字符串。
 * @param file_suffix 传递给验证函数的文件后缀。
 * @param counter 核心算法的执行次数。
 */
void test_work(const char* hint, const string& file_suffix, int counter = BENCH_ITERATIONS)
{
    // 使用智能指针管理内存
    auto input1 = std::make_shared<Mat>();
    auto input2 = std::make_shared<Mat>();
    gen_structured_images(*input1, *input2);

    Mat result(IMAGE_HEIGHT, IMAGE_WIDTH, CV_8UC1);

    spdlog::stopwatch sw;
    int c = 0;
    while (++c <= counter) {
        // --- 核心计算逻辑：图像加权和 ---
        addWeighted(*input1, ALPHA, *input2, BETA, GAMMA, result);
    }
    cust_stat("022_add_demo", sw.elapsed().count());
    CUST_LOGGER_CRITICAL("{},{}次耗时{}秒", hint, counter, sw.elapsed().count());

    validate_addWeighted_result(*input1, *input2, result, file_suffix);
}

/**
 * @brief 程序主入口，负责调度不同的测试任务。
 */
int main()
{
    init_elf_dir();
    printf("开始 addWeighted (图像加权和) 性能测试！\n\n");

    ::cust::enable(static_cast<int>(ive_accel_mode::DISABLED));
    test_work("加速前的opencv默认实现 (addWeighted)", "default");

    printf("\n");

    ::cust::enable(static_cast<int>(ive_accel_mode::ENABLED));
    test_work("加速后的ive实现 (addWeighted)", "ive");
    cust_stat("022_add_demo");
    printf("\n--- 测试完成 ---\n");

    return 0;
}