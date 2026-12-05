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
#include <opencv2/opencv.hpp>

namespace {

enum class ive_accel_mode : int {
    DISABLED = -1,
    ENABLED = 1,
};

constexpr int IMAGE_WIDTH = 720;
constexpr int IMAGE_HEIGHT = 576;
constexpr int SOBEL_DX_HOR = 1;
constexpr int SOBEL_DY_HOR = 0;
constexpr int SOBEL_DX_VER = 0;
constexpr int SOBEL_DY_VER = 1;
constexpr int SOBEL_KERNEL_SIZE = 3;
constexpr int SOBEL_SCALE = 1;
constexpr int SOBEL_DELTA = 0;
constexpr int BENCH_ITERATIONS = 100;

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
void save_mat_bin(const std::string& filename, const cv::Mat& mat)
{
    std::ofstream ofs(filename, std::ios::binary);
    if (!ofs) {
        throw std::runtime_error("Cannot open file: " + filename);
    }
    ofs.write((const char*) mat.data, mat.total() * mat.elemSize());
    ofs.close();
}
void load_mat_bin(const std::string& filename, cv::Mat& mat)
{
    std::ifstream ifs(filename, std::ios::binary);
    if (!ifs) {
        throw std::runtime_error("Cannot open file: " + filename);
    }
    ifs.read((char*) mat.data, mat.total() * mat.elemSize());
    ifs.close();
}
void test_work(const char* hint, int counter = BENCH_ITERATIONS)
{
    // 定义三幅图像
    ::cv::Mat input(IMAGE_HEIGHT, IMAGE_WIDTH, CV_8UC1);
    load_mat_bin(g_elf_dir + "/demo_png.yuv400", input);
    ::cv::Mat output_hor(IMAGE_HEIGHT, IMAGE_WIDTH, CV_16SC1);
    ::cv::Mat output_ver(IMAGE_HEIGHT, IMAGE_WIDTH, CV_16SC1);
    // 加载数据
    // 开始计时
    spdlog::stopwatch sw;
    int c = 0;
    // 执行指定次数的测试
    while (++c <= counter) {
        // 计算 x 方向的梯度
        cv::Sobel(input,
                  output_hor,
                  CV_16S,
                  SOBEL_DX_HOR,
                  SOBEL_DY_HOR,
                  SOBEL_KERNEL_SIZE,
                  SOBEL_SCALE,
                  SOBEL_DELTA,
                  cv::BORDER_DEFAULT);
        // 计算 y 方向的梯度
        cv::Sobel(input,
                  output_ver,
                  CV_16S,
                  SOBEL_DX_VER,
                  SOBEL_DY_VER,
                  SOBEL_KERNEL_SIZE,
                  SOBEL_SCALE,
                  SOBEL_DELTA,
                  cv::BORDER_DEFAULT);
    }
    // 显示测试结果
    cust_stat("003_sobel_demo", sw.elapsed().count());
    CUST_LOGGER_CRITICAL("{},{}次耗时{}秒", hint, counter, sw.elapsed().count());
    // 把output_hor和output_ver保存到文件中
    ::std::string prefix = hint;
    save_mat_bin(g_elf_dir + "/" + prefix + "_hor.bin", output_hor);
    save_mat_bin(g_elf_dir + "/" + prefix + "_ver.bin", output_ver);
}

int main()
{
    init_elf_dir();
    // 开展测试
    printf("开始测试！\n");
    ::cust::enable(static_cast<int>(ive_accel_mode::DISABLED));
    test_work("加速前的opencv默认实现");
    ::cust::enable(static_cast<int>(ive_accel_mode::ENABLED));
    test_work("加速后的ive实现");
    cust_stat("003_sobel_demo");
    return 0;
}