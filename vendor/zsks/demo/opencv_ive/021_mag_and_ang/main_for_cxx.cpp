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

#include <chrono>
#include <fstream>
#include <iostream>
#include <memory>
#include <opencv2/opencv.hpp>
#include <vector>

using namespace cv;
using namespace std;
using namespace std::chrono;

namespace {

enum class ive_accel_mode : int {
    DISABLED = -1,
    ENABLED = 1,
};

constexpr int PROC_PATH_BUF_SIZE = 4096;
constexpr int IMAGE_WIDTH = 512;
constexpr int IMAGE_HEIGHT = 512;
constexpr int LINE_WIDTH = 2;
constexpr int GRAY_MAX = 255;
constexpr int MID_GRAY = 128;
constexpr int GRID_STEP = 32;
constexpr int BENCH_ITERATIONS = 10;
constexpr double K_MICROSECONDS_PER_SECOND = 1000000.0;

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
 * @brief 生成测试图像 (8UC1灰度格式)
 */
auto gen_structured_gray_image() -> std::shared_ptr<cv::Mat>
{
    // 创建一个灰度渐变图像
    auto grayImage = std::make_shared<cv::Mat>(IMAGE_HEIGHT, IMAGE_WIDTH, CV_8UC1);

    // 创建从左到右的渐变
    for (int y = 0; y < IMAGE_HEIGHT; y++) {
        for (int x = 0; x < IMAGE_WIDTH; x++) {
            grayImage->at<uchar>(y, x) = static_cast<uchar>((x * GRAY_MAX) / IMAGE_WIDTH);
        }
    }

    // 添加一些垂直线条增加纹理
    for (int x = 0; x < IMAGE_WIDTH; x += GRID_STEP) {
        line(*grayImage, Point(x, 0), Point(x, IMAGE_HEIGHT), Scalar(GRAY_MAX), LINE_WIDTH);
    }

    // 添加一些水平线条
    for (int y = 0; y < IMAGE_HEIGHT; y += GRID_STEP) {
        line(*grayImage, Point(0, y), Point(IMAGE_WIDTH, y), Scalar(MID_GRAY), LINE_WIDTH);
    }

    return grayImage;
}

/**
 * @brief 验证处理结果并保存图像
 */
bool validate_result(
    const Mat& src, const Mat& dst_mag, const Mat& dst_ang, const string& implementation, const string& file_suffix)
{
    string src_filename = g_elf_dir + "/src_image_" + file_suffix + ".png";
    string dst_mag_filename = g_elf_dir + "/dst_mag_" + implementation + "_" + file_suffix + ".png";
    string dst_ang_filename = g_elf_dir + "/dst_ang_" + implementation + "_" + file_suffix + ".png";

    bool save1_success = imwrite(src_filename, src);
    bool save2_success = imwrite(dst_mag_filename, dst_mag);
    bool save3_success = imwrite(dst_ang_filename, dst_ang);
    if (save1_success && save2_success && save3_success) {
        cout << "--- 结果已保存 ---" << endl;
        cout << "源图像保存为: " << src_filename << endl;
        cout << implementation << " 幅度结果保存为: " << dst_mag_filename << endl;
        cout << implementation << " 角度结果保存为: " << dst_ang_filename << endl;
    } else {
        cerr << "错误: 图像保存失败!" << endl;
        return false;
    }

    return true;
}

/**
 * @brief 测试梯度幅度和角度计算功能
 */
void test_mag_and_ang(const char* hint,
                      const string& implementation,
                      const string& file_suffix,
                      int counter = BENCH_ITERATIONS)
{
    // 生成测试图像
    auto src_gray = gen_structured_gray_image();

    Mat mag_result(IMAGE_HEIGHT, IMAGE_WIDTH, CV_16UC1);
    Mat ang_result(IMAGE_HEIGHT, IMAGE_WIDTH, CV_8UC1);

    // 计时开始
    auto start = high_resolution_clock::now();

    int c = 0;
    while (++c <= counter) {
        cv::mag_and_ang(*src_gray, mag_result, ang_result);
    }

    // 计时结束
    auto end = high_resolution_clock::now();
    auto duration = duration_cast<microseconds>(end - start);
    double seconds = duration.count() / K_MICROSECONDS_PER_SECOND;
    cust_stat("021_mag_and_ang", seconds);
    CUST_LOGGER_CRITICAL("{},{}次耗时{}秒", hint, counter, seconds);

    validate_result(*src_gray, mag_result, ang_result, implementation, file_suffix);
}

/**
 * @brief 程序主入口
 */
int main()
{
    init_elf_dir();
    printf("开始梯度幅度和角度计算性能测试！\n\n");
    // 测试OpenCV实现
    ::cust::enable(static_cast<int>(ive_accel_mode::DISABLED));
    test_mag_and_ang("OpenCV实现", "opencv", "test1");
    printf("\n");
    // 测试IVE实现
    ::cust::enable(static_cast<int>(ive_accel_mode::ENABLED));
    test_mag_and_ang("IVE实现", "ive", "test2");
    cust_stat("021_mag_and_ang");
    printf("\n--- 测试完成 ---\n");

    return 0;
}