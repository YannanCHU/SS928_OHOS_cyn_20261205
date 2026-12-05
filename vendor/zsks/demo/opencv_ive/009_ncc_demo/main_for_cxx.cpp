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

#include <iomanip>
#include <iostream>
#include <memory>
#include <opencv2/opencv.hpp>
#include <random>
#include <vector>
namespace cust::mpp::ive {
// 用来表示初始化工作，有没有完成
bool inited();
} // namespace cust::mpp::ive

namespace {

enum class ive_accel_mode : int {
    DISABLED = -1,
    ENABLED = 1,
};

constexpr int IMAGE_WIDTH = 256;
constexpr int IMAGE_HEIGHT = 256;
constexpr int GRAY_MIN = 0;
constexpr int GRAY_MAX = 255;
constexpr int BENCH_ITERATIONS = 100;
constexpr double K_DENOM_EPSILON = 1e-6;
constexpr int LOG_PRECISION_INTEGER = 0;
constexpr int NCC_DISPLAY_PRECISION = 8;
constexpr double K_NCC_VALUE_MIN = -1.0;
constexpr double K_NCC_VALUE_MAX = 1.0;
constexpr double K_NCC_RANGE_EPSILON = 0.0001;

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

// 1. 定义图像尺寸常量
using CustMat = std::shared_ptr<cv::Mat>;

void gen_two_random_imgs(CustMat& src1, CustMat& src2)
{
    // 创建Mat对象但不使用OpenCV API填充数据
    src1 = std::make_shared<cv::Mat>(IMAGE_HEIGHT, IMAGE_WIDTH, CV_8UC1);
    src2 = std::make_shared<cv::Mat>(IMAGE_HEIGHT, IMAGE_WIDTH, CV_8UC1);

    // 获取指向图像数据的指针
    uint8_t* data1 = src1->data;
    uint8_t* data2 = src2->data;

    // 随机数生成器
    std::random_device rd;
    std::mt19937 gen1(rd()); // 第一个图像的随机数生成器
    std::mt19937 gen2(rd()); // 第二个图像的随机数生成器（使用不同的种子）
    std::uniform_int_distribution<> dis(GRAY_MIN, GRAY_MAX);

    // 填充第一个图像
    for (int i = 0; i < IMAGE_HEIGHT * IMAGE_WIDTH; ++i) {
        data1[i] = static_cast<uint8_t>(dis(gen1));
    }

    // 填充第二个图像
    for (int i = 0; i < IMAGE_HEIGHT * IMAGE_WIDTH; ++i) {
        data2[i] = static_cast<uint8_t>(dis(gen2));
    }
}

/**
 * @brief 验证NCC计算结果并以特定格式打印
 * * @param num 分子项
 * @param quad_sum1 分母项1
 * @param quad_sum2 分母项2
 * @param ncc_value 最终NCC值
 * @return true 验证通过 (NCC值在[-1, 1]范围内)
 * @return false 验证失败
 */
bool validate_ncc_result(double num, double quad_sum1, double quad_sum2, double ncc_value)
{
    std::cout << "--- 计算结果 ---" << std::endl;
    // 使用 std::fixed 和 setprecision(0) 来完整显示大的整数值
    std::cout << std::fixed << std::setprecision(LOG_PRECISION_INTEGER);
    std::cout << "Numerator (num):         " << num << std::endl;
    std::cout << "Denominator (quad_sum1): " << quad_sum1 << std::endl;
    std::cout << "Denominator (quad_sum2): " << quad_sum2 << std::endl;
    // 恢复精度用于显示NCC值
    std::cout << std::fixed << std::setprecision(NCC_DISPLAY_PRECISION) << "最终 NCC 值:           " << ncc_value <<
        std::endl;

    // NCC的理论值域为[-1, 1]，增加一个简单的范围检查
    if (ncc_value >= K_NCC_VALUE_MIN - K_NCC_RANGE_EPSILON && ncc_value <= K_NCC_VALUE_MAX + K_NCC_RANGE_EPSILON) {
        std::cout << "值域验证: 成功" << std::endl;
        return true;
    } else {
        std::cout << "值域验证: 失败" << std::endl;
        return false;
    }
}

/**
 * @brief NCC计算性能的核心测试函数
 * * @param hint 用于日志输出的描述性字符串
 * @param counter 核心操作的执行次数
 */
// 对于快速操作，增加迭代次数
void test_work(const char* hint, int a = -1, int counter = BENCH_ITERATIONS)
{
    // 准备输入数据
    CustMat src1;
    CustMat src2;
    gen_two_random_imgs(src1, src2);

    // 准备存放结果的变量
    double num = 0.0;
    double quad_sum1 = 0.0;
    double quad_sum2 = 0.0;
    double ncc_value = 0.0;
    // 启动计时器
    spdlog::stopwatch sw;
    int c = 0;
    while (++c <= counter) {
        // --- 核心计算逻辑开始 ---
        cv::ncc(*src1, *src2, num, quad_sum1, quad_sum2);

        ncc_value = 0.0;
        if (quad_sum1 > 0 && quad_sum2 > 0) {
            double denominator = sqrt(quad_sum1 * quad_sum2);
            if (denominator > K_DENOM_EPSILON) {
                ncc_value = num / denominator;
            }
        }
    }
    cust_stat("009_ncc_demo", sw.elapsed().count());
    CUST_LOGGER_CRITICAL("{},{}次耗时{}秒", hint, counter, sw.elapsed().count());
}

/**
 * @brief 程序主入口，负责调度不同的测试任务
 */
int main()
{
    printf("开始 NCC (归一化互相关) 性能测试！\n");
    ::cust::enable(static_cast<int>(ive_accel_mode::DISABLED));
    // 运行默认实现
    test_work("加速前的opencv默认实现 (NCC)");
    printf("\n"); // 增加一个换行，让输出更清晰
    ::cust::enable(static_cast<int>(ive_accel_mode::ENABLED));
    // 运行IVE或其它加速实现
    test_work("加速后的ive实现 (NCC)", 1);

    cust_stat("009_ncc_demo");
    return 0;
}