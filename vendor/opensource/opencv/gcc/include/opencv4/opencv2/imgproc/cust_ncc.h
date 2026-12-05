//
// Created by hf on 25-9-15.
//

#ifndef OPENCV_CUST_NCC_H
#define OPENCV_CUST_NCC_H

#include "opencv2/core.hpp"
#include "opencv2/core/mat.hpp"

namespace cv{
CV_EXPORTS void ncc(cv::Mat& src1_input,cv::Mat& src2_input,//
                    double& number,double& sum1,double& sum2);
}

#endif // OPENCV_CUST_NCC_H
