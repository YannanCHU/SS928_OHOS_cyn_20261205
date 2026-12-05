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
#include <random>
#include <vector>

// 使用 using namespace
using namespace cv;
using namespace std;

namespace {

enum class ive_accel_mode : int {
    DISABLED = -1,
    ENABLED = 1,
};

constexpr int IMAGE_WIDTH = 160;
constexpr int IMAGE_HEIGHT = 160;
constexpr int STRIPE_PERIOD = 15;
constexpr int STRIPE_WIDTH = 3;
constexpr int HOLE_COUNT = 20;
constexpr int CONNECTIVITY = 8;
constexpr unsigned int RNG_SEED = 12345;
constexpr int HOLE_RADIUS_MIN = 3;
constexpr int HOLE_RADIUS_MAX = 7;
constexpr int GRAY_MAX = 255;
constexpr int BINARY_MIN = 0;

} // namespace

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

const std::string INPUT_IMAGE_PATH = "./010.ccl_demo/ccl_input.png";

static void draw_vertical_stripes(uint8_t* data)
{
    for (int x = 0; x < IMAGE_WIDTH; x += STRIPE_PERIOD) {
        for (int line_offset = 0; line_offset < STRIPE_WIDTH; ++line_offset) {
            int current_x = x + line_offset;
            if (current_x >= IMAGE_WIDTH) {
                break;
            }
            for (int y = 0; y < IMAGE_HEIGHT; ++y) {
                data[y * IMAGE_WIDTH + current_x] = GRAY_MAX;
            }
        }
    }
}

static void draw_circle(uint8_t* data, int center_x, int center_y, int r)
{
    int r_sq = r * r;
    for (int y = center_y - r; y <= center_y + r; ++y) {
        for (int x = center_x - r; x <= center_x + r; ++x) {
            if (y < 0 || y >= IMAGE_HEIGHT || x < 0 || x >= IMAGE_WIDTH) {
                continue;
            }
            int dx = x - center_x;
            int dy = y - center_y;
            if (dx * dx + dy * dy <= r_sq) {
                data[y * IMAGE_WIDTH + x] = BINARY_MIN;
            }
        }
    }
}

static void add_random_holes(uint8_t* data)
{
    std::mt19937 rng(RNG_SEED);
    std::uniform_int_distribution<int> radiusDist(HOLE_RADIUS_MIN, HOLE_RADIUS_MAX);
    std::uniform_int_distribution<int> xDist(0, IMAGE_WIDTH - 1);
    std::uniform_int_distribution<int> yDist(0, IMAGE_HEIGHT - 1);

    for (int i = 0; i < HOLE_COUNT; ++i) {
        int r = radiusDist(rng);
        int center_x = std::max(r, std::min(xDist(rng), IMAGE_WIDTH - r - 1));
        int center_y = std::max(r, std::min(yDist(rng), IMAGE_HEIGHT - r - 1));
        draw_circle(data, center_x, center_y, r);
    }
}

std::shared_ptr<cv::Mat> GenStripesHoles()
{
    auto img = std::make_shared<cv::Mat>(IMAGE_HEIGHT, IMAGE_WIDTH, CV_8UC1);
    uint8_t* data = img->data;

    for (int i = 0; i < IMAGE_HEIGHT * IMAGE_WIDTH; ++i) {
        data[i] = BINARY_MIN;
    }

    draw_vertical_stripes(data);
    add_random_holes(data);

    return img;
}

auto GenBinaryImg() -> std::shared_ptr<cv::Mat>
{
    return GenStripesHoles();
}

static void test_work(const char* hint, int counter = 100)
{
    auto input = GenBinaryImg();
    Mat labels(IMAGE_HEIGHT, IMAGE_WIDTH, CV_8UC1);
    Mat stats;
    Mat centroids;
    int num_labels = 0;
    spdlog::stopwatch sw;
    int c = 0;
    while (++c <= counter) {
        num_labels = connectedComponentsWithStats(*input, labels, stats, centroids, CONNECTIVITY);
    }

    cust_stat("010_ccl_demo", sw.elapsed().count());
    CUST_LOGGER_CRITICAL("{},{}次耗时{}秒", hint, counter, sw.elapsed().count());
    cout << "连通区域数量为" << num_labels << endl;

    std::string fname(hint);
    std::replace_if(fname.begin(), fname.end(),
        [](char ch) { return ch == ':' || ch == '/' || ch == '\\' || ch == ' '; }, '_');
    fname += ".png";

    Mat vis;
    labels.convertTo(vis, CV_8UC1, static_cast<double>(GRAY_MAX) / num_labels);

    fname = g_elf_dir + "/" + fname;
    cv::imwrite(fname, vis);
    cout << "labels 已保存为 " << fname << endl;
}

int main()
{
    init_elf_dir();
    ::cust::enable(static_cast<int>(ive_accel_mode::DISABLED));
    printf("开始 CCL (连通域分析) 性能测试！\n");

    test_work("opencv_CCL");

    printf("\n");
    ::cust::enable(static_cast<int>(ive_accel_mode::ENABLED));
    test_work("ive_CCL");
    cust_stat("010_ccl_demo");

    return 0;
}