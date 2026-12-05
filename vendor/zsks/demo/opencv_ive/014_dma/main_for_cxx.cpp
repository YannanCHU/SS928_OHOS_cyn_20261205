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

constexpr int IMAGE_WIDTH = 4096;
constexpr int IMAGE_HEIGHT = 4096;
constexpr int LINE_WIDTH = 2;
constexpr int BENCH_ITERATIONS = 1000;
constexpr int GRAY_MAX = 255;
constexpr int MID_GRAY = 128;
constexpr int GRID_STEP = 32;
constexpr double K_MICROSECONDS_PER_SECOND = 1000000.0;

} // namespace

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
bool validate_result(const Mat& mat1, const Mat& mat2, double tolerance = 1e-6)
{
    // 检查矩阵尺寸是否相同
    if (mat1.size() != mat2.size()) {
        cout << "矩阵尺寸不同: mat1=" << mat1.size() << ", mat2=" << mat2.size() << endl;
        return false;
    }

    // 检查矩阵类型是否相同
    if (mat1.type() != mat2.type()) {
        cout << "矩阵类型不同: mat1=" << mat1.type() << ", mat2=" << mat2.type() << endl;
        return false;
    }

    // 比较矩阵内容
    Mat diff;
    if (mat1.depth() == CV_32F || mat1.depth() == CV_64F) {
        // 对于浮点矩阵，使用带容差的比较
        absdiff(mat1, mat2, diff);
        Mat mask = diff > tolerance;
        if (countNonZero(mask) > 0) {
            cout << "矩阵内容不同: " << countNonZero(mask) << " 个像素超过容差 " << tolerance << endl;
            return false;
        }
    } else {
        // 对于整数矩阵，使用精确比较
        compare(mat1, mat2, diff, CMP_NE);
        int different_pixels = countNonZero(diff);
        if (different_pixels > 0) {
            cout << "矩阵内容不同: " << different_pixels << " 个像素不匹配" << endl;
            return false;
        }
    }

    cout << "矩阵验证通过: 两个矩阵完全相同" << endl;
    return true;
}

/**
 * @brief 测试梯度幅度和角度计算功能
 */
void test_dma_copy(const char* hint,
                   const string& implementation,
                   const string& file_suffix,
                   int counter = BENCH_ITERATIONS)
{
    // 生成测试图像
    auto src_gray = gen_structured_gray_image();

    Mat dst(IMAGE_HEIGHT, IMAGE_WIDTH, CV_8UC1);

    // 计时开始
    auto start = high_resolution_clock::now();

    int c = 0;
    while (++c <= counter) {
        src_gray->copyTo(dst);
    }

    // 计时结束
    auto end = high_resolution_clock::now();
    auto duration = duration_cast<microseconds>(end - start);
    double seconds = duration.count() / K_MICROSECONDS_PER_SECOND;
    cust_stat("014_dma", seconds);
    CUST_LOGGER_CRITICAL("{},{}次耗时{}秒", hint, counter, seconds);

    // 验证拷贝结果
    bool is_valid = validate_result(*src_gray, dst);
    if (is_valid) {
        cout << "数据拷贝验证成功!" << endl;
    } else {
        cout << "数据拷贝验证失败!" << endl;
    }
}

/**
 * @brief 程序主入口
 */
int main()
{
    printf("开始梯度幅度和角度计算性能测试！\n\n");
    // 测试OpenCV实现
    ::cust::enable(static_cast<int>(ive_accel_mode::DISABLED));
    test_dma_copy("OpenCV实现", "opencv", "test1");
    printf("\n");
    // 测试IVE实现
    ::cust::enable(static_cast<int>(ive_accel_mode::ENABLED));
    test_dma_copy("IVE实现", "ive", "test2");
    cust_stat("014_dma");
    printf("\n--- 测试完成 ---\n");

    return 0;
}