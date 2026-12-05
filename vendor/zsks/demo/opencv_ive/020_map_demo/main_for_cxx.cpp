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
constexpr int LUT_VALUE_MID = 100;
constexpr int LUT_VALUE_HIGH = 255;
constexpr int LUT_INPUT_THRESHOLD_HIGH = 200;
constexpr int LUT_TABLE_SIZE = 256;
constexpr int GRAY_MAX = 255;
constexpr int BENCH_ITERATIONS = 1000;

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
 * @brief 生成一个从黑到白的平滑渐变灰度图，用于测试LUT。
 * @return 返回一个包含该灰度图像的智能指针。
 */
auto gen_structured_grayscale_image() -> std::shared_ptr<cv::Mat>
{
    auto image = std::make_shared<cv::Mat>(IMAGE_HEIGHT, IMAGE_WIDTH, CV_8UC1);

    // 创建一个从0到255的水平渐变
    for (int x = 0; x < image->cols; ++x) {
        uchar value = static_cast<uchar>((double) x / (image->cols - 1) * GRAY_MAX);
        image->col(x).setTo(Scalar(value));
    }
    return image;
}

/**
 * @brief 根据指定的规则初始化并创建一个OpenCV格式的查找表。
 * @return 返回一个 CV_8UC1 类型的 Mat 作为查找表。
 */
auto create_lookup_table() -> cv::Mat
{
    Mat lut(1, LUT_TABLE_SIZE, CV_8UC1);
    for (int i = 0; i < LUT_TABLE_SIZE; i++) {
        if (i <= LUT_INPUT_THRESHOLD_HIGH) {
            lut.at<uchar>(i) = LUT_VALUE_MID;
        } else {
            lut.at<uchar>(i) = LUT_VALUE_HIGH;
        }
    }
    return lut;
}

/**
 * @brief 验证LUT操作的结果，并保存输入和输出图像。
 * @param original_img 原始的输入灰度图。
 * @param result_img 经过LUT处理后的结果图像。
 * @param file_suffix 用于生成唯一文件名的后缀字符串。
 * @return 操作成功返回true。
 */
bool validate_lut_result(const Mat& original_img, const Mat& result_img, const string& file_suffix)
{
    string input_filename = g_elf_dir + "/structured_input_" + file_suffix + ".png";
    string output_filename = g_elf_dir + "/lut_output_" + file_suffix + ".png";

    bool save_input_success = imwrite(input_filename, original_img);
    bool save_output_success = imwrite(output_filename, result_img);
    if (save_input_success && save_output_success) {
        cout << "--- 结果已保存 ---" << endl;
        cout << "已将渐变输入图保存为: " << input_filename << endl;
        cout << "已将LUT转换结果图保存为: " << output_filename << endl;
    } else {
        cerr << "错误: 图像保存失败!" << endl;
        return false;
    }

    return true;
}

/**
 * @brief LUT性能测试的核心函数。
 * @param hint 用于在日志中标识当前测试的描述性字符串。
 * @param file_suffix 传递给验证函数的文件后缀。
 * @param counter 核心算法的执行次数。
 */
void test_work(const char* hint, const string& file_suffix, int counter = BENCH_ITERATIONS)
{
    auto input = gen_structured_grayscale_image();
    auto lut = create_lookup_table();

    Mat result(IMAGE_HEIGHT, IMAGE_WIDTH, CV_8UC1);

    spdlog::stopwatch sw;
    int c = 0;
    while (++c <= counter) {
        // --- 核心计算逻辑：应用查找表 ---
        LUT(*input, lut, result);
    }
    cust_stat("020_map_demo", sw.elapsed().count());
    CUST_LOGGER_CRITICAL("{},{}次耗时{}秒", hint, counter, sw.elapsed().count());

    validate_lut_result(*input, result, file_suffix);
}

/**
 * @brief 程序主入口，负责调度不同的测试任务。
 */
int main()
{
    init_elf_dir();
    printf("开始 LUT (查找表) 计算性能测试！\n\n");
    ::cust::enable(static_cast<int>(ive_accel_mode::DISABLED));
    test_work("加速前的opencv默认实现 (LUT)", "default");
    printf("\n");
    ::cust::enable(static_cast<int>(ive_accel_mode::ENABLED));
    test_work("加速后的ive实现 (LUT)", "ive");
    cust_stat("020_map_demo");
    printf("\n--- 测试完成 ---\n");

    return 0;
}