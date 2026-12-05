//
// Created by hf on 25-9-15.
//

#ifndef OPENCV_CUST_THRESHOLD_S16_H
#define OPENCV_CUST_THRESHOLD_S16_H

#include "opencv2/core.hpp"
#include "opencv2/core/mat.hpp"

namespace cv{
CV_EXPORTS void threshold_s16(cv::Mat& input, cv::Mat& output,
                                       double MIN_VAL, double MAX_VAL);
}

#endif // OPENCV_CUST_THRESHOLD_S16_H
