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
constexpr int IMAGE_WIDTH = 1920;
constexpr int IMAGE_HEIGHT = 1080;
constexpr int HIST_SIZE = 256;
constexpr int GRAY_MAX = 255;
constexpr int GRAY_MIN = 0;
constexpr int MID_GRAY = 128;
constexpr int HIST_RANGE_MAX = 256;
constexpr int HIST_VISUAL_WIDTH = 512;
constexpr int HIST_VISUAL_HEIGHT = 400;
constexpr int HIST_LINE_WIDTH = 2;
constexpr int HIST_BG_GRAY = 20;
constexpr int HIST_LINE_GRAY = 200;
constexpr int BENCH_ITERATIONS = 100;
constexpr int HIST_RESULT_COLS = 1024;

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
 * @brief 生成一个结构化的、便于观察直方图的灰度图像。
 * @return 返回一个包含该灰度图像的智能指针。
 */
auto gen_structured_grayscale_image() -> std::shared_ptr<cv::Mat>
{
    auto image = std::make_shared<cv::Mat>(IMAGE_HEIGHT, IMAGE_WIDTH, CV_8UC1);
    int quarter_width = IMAGE_WIDTH / 4;

    // 1. 左侧1/4为纯黑 (0)
    (*image)(Rect(0, 0, quarter_width, IMAGE_HEIGHT)).setTo(Scalar(GRAY_MIN));

    // 2. 中左侧1/4为中灰 (128)
    (*image)(Rect(quarter_width, 0, quarter_width, IMAGE_HEIGHT)).setTo(Scalar(MID_GRAY));

    // 3. 中右侧1/4为纯白 (255)
    (*image)(Rect(quarter_width * 2, 0, quarter_width, IMAGE_HEIGHT))
        .setTo(Scalar(GRAY_MAX)); /* 2: third quarter starts after two quarter blocks */

    // 4. 右侧1/4为从黑到白的水平渐变
    Mat gradient_roi = (*image)(Rect(quarter_width * 3, 0, IMAGE_WIDTH - quarter_width * 3, IMAGE_HEIGHT));
    for (int x = 0; x < gradient_roi.cols; ++x) {
        uchar value = static_cast<uchar>((double) x / (gradient_roi.cols - 1) * GRAY_MAX);
        gradient_roi.col(x).setTo(Scalar(value));
    }

    return image;
}

/**
 * @brief 验证直方图的计算结果，并保存相关的可视化图和数据文件。
 * @param original_img 原始的输入灰度图。
 * @param hist 计算得到的直方图数据 (CV_32F)。
 * @param file_suffix 用于生成唯一文件名的后缀字符串。
 * @return 操作成功返回true。
 */
bool validate_histogram_result(const Mat& original_img, const Mat& hist, const string& file_suffix)
{
    // 1. 保存原始输入图
    string input_filename = g_elf_dir + "/structured_input_" + file_suffix + ".png";
    imwrite(input_filename, original_img);
    cout << "已将结构化输入图保存为: " << input_filename << endl;

    string csv_filename = g_elf_dir + "/histogram_data_" + file_suffix + ".csv";
    ofstream hist_file(csv_filename);
    if (hist_file.is_open()) {
        hist_file << "Bin,Value\n";
        for (int i = 0; i < HIST_SIZE; i++) {
            hist_file << i << "," << hist.at<float>(i) << "\n";
        }
        hist_file.close();
        cout << "已将直方图数据保存到: " << csv_filename << endl;
    }

    const int hist_width = HIST_VISUAL_WIDTH;
    const int hist_height = HIST_VISUAL_HEIGHT;
    const int bin_width = cvRound((double) hist_width / HIST_SIZE);
    Mat hist_image(hist_height, hist_width, CV_8UC3, Scalar(HIST_BG_GRAY, HIST_BG_GRAY, HIST_BG_GRAY));

    Mat normalized_hist;
    normalize(hist, normalized_hist, GRAY_MIN, hist_image.rows, NORM_MINMAX);

    for (int i = 1; i < HIST_SIZE; i++) {
        line(hist_image,
             Point(bin_width * (i - 1), hist_height - cvRound(normalized_hist.at<float>(i - 1))),
             Point(bin_width * i, hist_height - cvRound(normalized_hist.at<float>(i))),
             Scalar(HIST_LINE_GRAY, HIST_LINE_GRAY, HIST_LINE_GRAY),
             HIST_LINE_WIDTH);
    }

    string hist_img_filename = "histogram_visual_" + file_suffix + ".png";
    imwrite(hist_img_filename, hist_image);
    cout << "已将直方图(可视化版)保存为: " << hist_img_filename << endl;

    return true;
}

/**
 * @brief 直方图计算性能测试的核心函数。
 * @param hint 用于在日志中标识当前测试的描述性字符串。
 * @param file_suffix 传递给验证函数的文件后缀。
 * @param counter 核心算法的执行次数。
 */
void test_work(const char* hint, const string& file_suffix, int counter = BENCH_ITERATIONS)
{
    auto input = gen_structured_grayscale_image();

    Mat result(1, HIST_RESULT_COLS, CV_8UC1);
    float range[] = {GRAY_MIN, static_cast<float>(HIST_RANGE_MAX)};
    const float* hist_range = {range};

    spdlog::stopwatch sw;
    int c = 0;
    auto mask = Mat();
    while (++c <= counter) {
        // --- 核心计算逻辑：计算直方图 ---
        calcHist(&(*input), 1, 0, mask, result, 1, &HIST_SIZE, &hist_range);
    }
    cust_stat("019_hist_demo", sw.elapsed().count());
    CUST_LOGGER_CRITICAL("{},{}次耗时{}秒", hint, counter, sw.elapsed().count());

    validate_histogram_result(*input, result, file_suffix);
}

/**
 * @brief 程序主入口，负责调度不同的测试任务。
 */
int main()
{
    init_elf_dir();
    printf("开始 Histogram (直方图) 计算性能测试！\n\n");
    ::cust::enable(static_cast<int>(ive_accel_mode::DISABLED));
    test_work("加速前的opencv默认实现 (Histogram)", "default");
    printf("\n");
    ::cust::enable(static_cast<int>(ive_accel_mode::ENABLED));
    test_work("加速后的ive实现 (Histogram)", "ive");
    cust_stat("019_hist_demo");
    printf("\n--- 测试完成 ---\n");

    return 0;
}