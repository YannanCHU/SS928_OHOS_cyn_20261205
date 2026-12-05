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
#include <memory>
#include <opencv2/opencv.hpp>

using namespace cv;
using namespace std;

namespace {

enum class ive_accel_mode : int {
    DISABLED = -1,
    ENABLED = 1,
};

constexpr int IMAGE_WIDTH = 640;
constexpr int IMAGE_HEIGHT = 480;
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

::std::shared_ptr<::cv::Mat> gen_random_img(int width, int height)
{
    auto result = ::std::make_shared<::cv::Mat>(height, width, CV_8UC1);
    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            result->at<uchar>(i, j) = (rand() % RANDOM_BINARY_MODULO) ? GRAY_MAX : BINARY_MIN;
        }
    }
    return result;
}

bool validateBitwiseAnd(const Mat& img1, const Mat& img2, const Mat& result)
{
    if (img1.size() != img2.size() || img1.size() != result.size()) {
        cerr << "错误：图像尺寸不匹配" << endl;
        return false;
    }

    for (int r = 0; r < result.rows; r++) {
        for (int c = 0; c < result.cols; c++) {
            uchar p1 = img1.at<uchar>(r, c);
            uchar p2 = img2.at<uchar>(r, c);
            uchar res = result.at<uchar>(r, c);

            // 验证相与逻辑：仅当两图对应像素均为255时结果才为255
            uchar expected = ((p1 == GRAY_MAX) && (p2 == GRAY_MAX)) ? GRAY_MAX : BINARY_MIN;

            if (res != expected) {
                cerr << "验证失败：位置(" << r << "," << c << ") "
                     << "实际=" << (int) res << " 预期=" << (int) expected << " (输入值: " << (int) p1 << ","
                     << (int) p2 << ")" << endl;
                return false;
            }
        }
    }
    cout << "通过验证" << endl;
    return true;
}

void test_work(const char* hint, int counter = 3000)
{
    // 生成两幅随机图
    auto img1 = gen_random_img(IMAGE_WIDTH, IMAGE_HEIGHT);
    auto img2 = gen_random_img(IMAGE_WIDTH, IMAGE_HEIGHT);
    ::cv::Mat result;
    // 开始计时
    spdlog::stopwatch sw;
    int c = 0;
    // 执行指定次数的测试
    while (++c <= counter) {
        // 2.用opencv来算
        bitwise_and(*img1, *img2, result);
    }
    // 显示测试结果
    cust_stat("004_bin_and_demo", sw.elapsed().count());
    CUST_LOGGER_CRITICAL("{},{}次耗时{}秒", hint, counter, sw.elapsed().count());
    // 3.自己核对一遍
    validateBitwiseAnd(*img1, *img2, result);
}

int main()
{
    // 开展测试
    printf("开始测试！\n");
    ::cust::enable(static_cast<int>(ive_accel_mode::DISABLED));
    test_work("加速前的opencv默认实现");
    ::cust::enable(static_cast<int>(ive_accel_mode::ENABLED));
    test_work("加速后的ive实现");
    cust_stat("004_bin_and_demo");
    return 0;
}