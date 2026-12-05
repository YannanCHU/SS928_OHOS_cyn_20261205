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

constexpr int IMAGE_WIDTH = 640;
constexpr int IMAGE_HEIGHT = 480;
constexpr int MORPH_KERNEL_SIZE = 3;
constexpr int BENCH_ITERATIONS = 1000;
constexpr int GRAY_MAX = 255;
constexpr int BINARY_MIN = 0;
constexpr int RANDOM_BINARY_MODULO = 2;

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

std::shared_ptr<Mat> GenRandomImg(int width, int height)
{
    auto result = std::make_shared<Mat>(height, width, CV_8UC1);
    uchar* data = result->ptr<uchar>(0);
    int total_pixels = width * height;

    for (int i = 0; i < total_pixels; i++) {
        data[i] = (rand() % RANDOM_BINARY_MODULO) ? GRAY_MAX : BINARY_MIN;
    }

    return result;
}

static uchar CalculateDilatedPixel(const Mat& img, const Mat& kernel, int r, int c)
{
    int kernel_rows = kernel.rows;
    int kernel_cols = kernel.cols;
    int anchor_x = kernel_cols / 2;
    int anchor_y = kernel_rows / 2;
    const uchar* imgData = img.ptr<uchar>(0);
    int img_step = img.step1();
    uchar maxVal = BINARY_MIN;
    int row_begin = std::max(0, r - anchor_y);
    int row_end = std::min(img.rows, r + kernel_rows - anchor_y);
    int col_begin = std::max(0, c - anchor_x);
    int col_end = std::min(img.cols, c + kernel_cols - anchor_x);

    for (int row = row_begin; row < row_end; row++) {
        int kernel_row = row - r + anchor_y;

        for (int col = col_begin; col < col_end; col++) {
            int kernel_col = col - c + anchor_x;
            if (kernel.at<uchar>(kernel_row, kernel_col) == 0) {
                continue;
            }

            uchar pixelVal = imgData[row * img_step + col];
            if (pixelVal > maxVal) {
                maxVal = pixelVal;
            }
        }
    }

    return maxVal;
}

bool ValidateDilate(const Mat& img, const Mat& result, const Mat& kernel)
{
    if (img.size() != result.size()) {
        cerr << "错误：图像尺寸不匹配" << endl;
        return false;
    }

    const uchar* resultData = result.ptr<uchar>(0);
    int result_step = result.step1();

    for (int r = 0; r < img.rows; r++) {
        for (int c = 0; c < img.cols; c++) {
            uchar maxVal = CalculateDilatedPixel(img, kernel, r, c);
            uchar resVal = resultData[r * result_step + c];
            if (resVal != maxVal) {
                cerr << "验证失败：位置(" << r << "," << c << ") "
                     << "实际=" << (int) resVal << " 预期=" << (int) maxVal << endl;
                return false;
            }
        }
    }

    cout << "膨胀操作验证通过" << endl;
    return true;
}

static void test_work(const char* hint, int counter = BENCH_ITERATIONS)
{
    auto img = GenRandomImg(IMAGE_WIDTH, IMAGE_HEIGHT);
    Mat result(IMAGE_HEIGHT, IMAGE_WIDTH, CV_8UC1);

    Mat kernel = getStructuringElement(MORPH_RECT, Size(MORPH_KERNEL_SIZE, MORPH_KERNEL_SIZE));

    spdlog::stopwatch sw;
    int c = 0;
    while (++c <= counter) {
        dilate(*img, result, kernel);
    }
    cust_stat("001_dilate_demo", sw.elapsed().count());
    CUST_LOGGER_CRITICAL("{}, {}次耗时{}秒", hint, counter, sw.elapsed().count());
    ValidateDilate(*img, result, kernel);
}

int main()
{
    // 开展测试
    printf("开始测试！\n");
    ::cust::enable(static_cast<int>(ive_accel_mode::DISABLED));
    test_work("加速前的opencv默认实现");
    ::cust::enable(static_cast<int>(ive_accel_mode::ENABLED));
    test_work("加速后的ive实现");
    cust_stat("001_dilate_demo");
    return 0;
}