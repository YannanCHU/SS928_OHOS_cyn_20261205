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

#include <fstream>
#include <iomanip>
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
constexpr int IMAGE_WIDTH = 1280;
constexpr int IMAGE_HEIGHT = 720;
constexpr int GRAY_MAX = 255;
constexpr int GRAY_MIN = 0;
constexpr int NORM_MIN = 0;
constexpr int NORM_MAX = 255;
constexpr int BENCH_ITERATIONS = 50;
constexpr int INTEGRAL_VERIFY_COUNT = 50;
constexpr int INTEGRAL_DUMP_SIZE = 50;
constexpr int RAND_SEED = 0;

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

bool verifyIntegral(const cv::Mat& image, const cv::Mat& integral);
void saveIntegralToText(const cv::Mat& integral, const std::string& filename, int max_rows, int max_cols);

/**
 * @brief 生成一个结构化的、便于观察的灰度图像。
 * @return 返回一个包含该灰度图像的智能指针。
 */
auto gen_structured_grayscale_image() -> std::shared_ptr<cv::Mat>
{
    auto image = std::make_shared<cv::Mat>(IMAGE_HEIGHT, IMAGE_WIDTH, CV_8UC1);

    // 1. 左侧1/3为纯黑
    (*image)(Rect(0, 0, IMAGE_WIDTH / 3, IMAGE_HEIGHT)).setTo(Scalar(GRAY_MIN));

    // 2. 右侧1/3为纯白
    (*image)(Rect(IMAGE_WIDTH * 2 / 3, 0, IMAGE_WIDTH / 3, IMAGE_HEIGHT))
        .setTo(Scalar(GRAY_MAX)); /* 2: right-third region starts at two-thirds width */

    // 3. 中间1/3为从黑到白的垂直渐变
    Mat middle_part = (*image)(Rect(IMAGE_WIDTH / 3, 0, IMAGE_WIDTH / 3, IMAGE_HEIGHT));
    for (int y = 0; y < middle_part.rows; ++y) {
        uchar value = static_cast<uchar>((double) y / (middle_part.rows - 1) * GRAY_MAX);
        middle_part.row(y).setTo(Scalar(value));
    }

    return image;
}

/**
 * @brief 验证积分图的计算结果，并保存相关的可视化图和数据文件。
 * @param original_img 原始的输入灰度图。
 * @param integral_img 计算得到的积分图 (CV_32S)。
 * @param file_suffix 用于生成唯一文件名的后缀字符串。
 * @return 如果所有验证都通过，返回true。
 */
bool validate_integral_result(const Mat& original_img, const Mat& integral_img, const string& file_suffix)
{
    // 1. 保存原始输入图
    string input_filename = g_elf_dir + "/structured_input_" + file_suffix + ".png";
    imwrite(input_filename, original_img);
    cout << "已将结构化输入图保存为: " << input_filename << endl;

    // 2. 创建并保存积分图的可视化版本
    Mat integral_visual;
    normalize(integral_img, integral_visual, NORM_MIN, NORM_MAX, NORM_MINMAX, CV_8U);
    string visual_filename = g_elf_dir + "/integral_visual_" + file_suffix + ".png";
    imwrite(visual_filename, integral_img);
    cout << "已将积分图(可视化版)保存为: " << visual_filename << endl;

    // 3. 将积分图的局部数据保存到文本文件，便于精确检查
    string text_filename = g_elf_dir + "/integral_partial_" + file_suffix + ".txt";
    saveIntegralToText(integral_img, text_filename, INTEGRAL_DUMP_SIZE, INTEGRAL_DUMP_SIZE); // 保存左上角50x50的数据
    // 4. 对积分图的正确性进行严格的随机抽样验证
    cout << "\n正在验证积分图正确性..." << endl;
    if (verifyIntegral(original_img, integral_img)) {
        cout << "✅ 积分图验证通过!" << endl;
        return true;
    } else {
        cerr << "❌ 积分图验证失败!" << endl;
        return false;
    }
}

/**
 * @brief 积分图计算性能测试的核心函数。
 * @param hint 用于在日志中标识当前测试的描述性字符串。
 * @param file_suffix 传递给验证函数的文件后缀。
 * @param counter 核心算法的执行次数。
 */
void test_work(const char* hint, const string& file_suffix, int counter = BENCH_ITERATIONS)
{
    // 初始化随机数生成器，确保每次验证的随机区域一致
    srand(RAND_SEED);
    auto input = gen_structured_grayscale_image();

    Mat result(IMAGE_HEIGHT, IMAGE_WIDTH, CV_32S);

    spdlog::stopwatch sw;
    int c = 0;
    while (++c <= counter) {
        // --- 核心计算逻辑：计算积分图 ---
        integral(*input, result, CV_32S);
    }
    cust_stat("018_integ_demo", sw.elapsed().count());
    CUST_LOGGER_CRITICAL("{},{}次耗时{}秒", hint, counter, sw.elapsed().count());
    validate_integral_result(*input, result, file_suffix);
}

/**
 * @brief 程序主入口，负责调度不同的测试任务。
 */
int main()
{
    init_elf_dir();
    printf("开始 Integral Image (积分图) 计算性能测试！\n\n");

    ::cust::enable(static_cast<int>(ive_accel_mode::DISABLED));
    test_work("加速前的opencv默认实现 (Integral)", "default");

    printf("\n");

    ::cust::enable(static_cast<int>(ive_accel_mode::ENABLED));
    test_work("加速后的ive实现 (Integral)", "ive");
    cust_stat("018_integ_demo");
    printf("\n--- 测试完成 ---\n");

    return 0;
}

bool verifyIntegral(const cv::Mat& image, const cv::Mat& integral)
{
    if (integral.type() != CV_32S) {
        std::cerr << "错误: 积分图不是 CV_32S 类型!" << std::endl;
        return false;
    }

    // 检查尺寸是否匹配（现在积分图与原始图像尺寸相同）
    if (integral.rows != image.rows || integral.cols != image.cols) {
        std::cerr << "尺寸不匹配! 图像尺寸: " << image.rows << "x" << image.cols << ", 积分图尺寸: " << integral.rows
                  << "x" << integral.cols << std::endl;
        return false;
    }

    const int test_count = INTEGRAL_VERIFY_COUNT;
    int errors = 0;

    for (int i = 0; i < test_count; i++) {
        int x1 = rand() % image.cols;
        int y1 = rand() % image.rows;
        int width = rand() % (image.cols - x1) + 1;
        int height = rand() % (image.rows - y1) + 1;

        int x2 = x1 + width - 1;
        int y2 = y1 + height - 1;

        int a = (x1 > 0 && y1 > 0) ? integral.at<int>(y1 - 1, x1 - 1) : 0;
        int b = (y1 > 0) ? integral.at<int>(y1 - 1, x2) : 0;
        int c = (x1 > 0) ? integral.at<int>(y2, x1 - 1) : 0;
        int d = integral.at<int>(y2, x2);

        int integral_sum = d - b - c + a;

        double direct_sum = cv::sum(image(cv::Rect(x1, y1, width, height)))[0];
        if (std::abs(static_cast<double>(integral_sum) - direct_sum) > 1.0) {
            errors++;
            std::cerr << "区域 (" << x1 << "," << y1 << ") - (" << x2 << "," << y2 << ") 不匹配: 积分图=" << integral_sum
                      << ", 直接计算=" << direct_sum << std::endl;
        }
    }

    if (errors > 0) {
        std::cerr << "发现 " << errors << "/" << test_count << " 个区域和不匹配!" << std::endl;
        return false;
    }

    std::cout << "所有 " << test_count << " 个测试区域都匹配!" << std::endl;
    return true;
}

/**
 * @brief 将积分图的数值数据保存到文本文件，便于调试和检查。
 */
void saveIntegralToText(const cv::Mat& integral, const std::string& filename, int max_rows = 0, int max_cols = 0)
{
    ofstream out_file(filename);
    if (!out_file.is_open()) {
        cerr << "错误: 无法打开文件 " << filename << " 进行写入!" << endl;
        return;
    }

    out_file << right << fixed;
    int rows = (max_rows > 0 && max_rows < integral.rows) ? max_rows : integral.rows;
    int cols = (max_cols > 0 && max_cols < integral.cols) ? max_cols : integral.cols;

    double min_val;
    double max_val;
    minMaxLoc(integral, &min_val, &max_val);
    int width = static_cast<int>(std::log10(max_val)) + 4;

    for (int y = 0; y < rows; y++) {
        for (int x = 0; x < cols; x++) {
            out_file << setw(width) << integral.at<int>(y, x);
        }
        out_file << endl;
    }
    out_file.close();
    cout << "已将部分积分图数据保存到 " << filename << endl;
}