//
// Created by hf on 25-9-15.
//

#ifndef OPENCV_CUST_THRESHOLD_U16_H
#define OPENCV_CUST_THRESHOLD_U16_H

#include "opencv2/core.hpp"
#include "opencv2/core/mat.hpp"

namespace cv{
CV_EXPORTS void threshold_u16(cv::Mat& input, cv::Mat& output,
                              double MIN_VAL, double MAX_VAL);
}

#endif // OPENCV_CUST_THRESHOLD_U16_H
