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
#include <iomanip>
#include <iostream>
#include <memory>
#include <opencv2/opencv.hpp>
using namespace cv;
using namespace std;

namespace {

enum class ive_accel_mode : int {
    DISABLED = -1,
    ENABLED = 1,
};

constexpr int SRC_WIDTH = 320;
constexpr int SRC_HEIGHT = 240;
constexpr int DST_WIDTH = 640;
constexpr int DST_HEIGHT = 480;
constexpr int BENCH_ITERATIONS = 100;
constexpr int RAND_GRAY_MIN = 0;
constexpr int RAND_GRAY_MAX = 256;

} // namespace

/** 可执行文件所在目录（不含末尾斜杠），供资源路径拼接等复用 */
std::string g_elf_dir;

static void init_elf_dir()
{
    char buf[4096];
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
// 1. 定义图像尺寸
::std::shared_ptr<::cv::Mat> gen_random_img()
{
    auto result = ::std::make_shared<::cv::Mat>(SRC_HEIGHT, SRC_WIDTH, CV_8UC1);
    // 使用OpenCV的函数填充0-255的随机灰度值
    cv::randu(*result, cv::Scalar(RAND_GRAY_MIN), cv::Scalar(RAND_GRAY_MAX));
    std::cout << "已生成 " << SRC_WIDTH << "x" << SRC_HEIGHT << " 的随机源图像。" << std::endl;
    return result;
}

bool validateBitwiseSub(const Mat& dst_mat)
{
    // 验证输出尺寸是否正确
    bool result;
    if (dst_mat.cols == DST_WIDTH && dst_mat.rows == DST_HEIGHT) {
        std::cout << "尺寸验证: 成功" << std::endl;
        result = true;
    } else {
        std::cout << "需要宽度" << DST_WIDTH << ";实际宽度是:" << dst_mat.cols << std::endl;
        std::cout << "需要高度" << DST_HEIGHT << ";实际高度是:" << dst_mat.rows << std::endl;
        std::cout << "尺寸验证: 失败" << std::endl;
        result = false;
    }

    ::std::string filename = g_elf_dir + "/resized_image_opencv.png";
    try {
        if (cv::imwrite(filename, dst_mat)) {
            std::cout << "已将放大后的图像保存到文件: " << filename << std::endl;
        } else {
            std::cerr << "错误: 无法保存图像文件。" << std::endl;
        }
    } catch (const cv::Exception& ex) {
        std::cerr << "OpenCV 错误: " << ex.what() << std::endl;
    }
    return result;
}

void test_work(const char* hint, Mat* input, int counter = BENCH_ITERATIONS)
{
    cv::Mat dst_mat(DST_HEIGHT, DST_WIDTH, CV_8UC1);

    spdlog::stopwatch sw;
    int c = 0;
    // 执行指定次数的测试
    while (++c <= counter) {
        cv::resize(*input,                          // 输入图像
                   dst_mat,                         // 输出图像
                   cv::Size(DST_WIDTH, DST_HEIGHT), // 目标尺寸
                   0,                               // fx, 水平缩放比例，设为0则由dsize计算
                   0,                               // fy, 垂直缩放比例，设为0则由dsize计算
                   cv::INTER_LINEAR);               // 插值方法：双线性插值
    }
    // 显示测试结果
    cust_stat("008_resize_demo", sw.elapsed().count());
    CUST_LOGGER_CRITICAL("{},{}次耗时{}秒", hint, counter, sw.elapsed().count());
    validateBitwiseSub(dst_mat);
}

int main()
{
    init_elf_dir();
    // 开展测试
    printf("开始测试！\n");

    ::cust::enable(static_cast<int>(ive_accel_mode::DISABLED));
    auto input = gen_random_img();
    test_work("加速前的opencv默认实现", input.get());

    ::cust::enable(static_cast<int>(ive_accel_mode::ENABLED));
    test_work("加速后的ive实现", input.get());
    cust_stat("008_resize_demo");
    return 0;
}