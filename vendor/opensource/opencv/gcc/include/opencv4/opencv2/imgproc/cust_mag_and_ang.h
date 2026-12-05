//
// Created by hf on 25-9-18.
//

#ifndef OPENCV_CUST_MAG_AND_ANG_H
#define OPENCV_CUST_MAG_AND_ANG_H

#include "opencv2/core.hpp"
#include "opencv2/core/mat.hpp"

namespace cv {
CV_EXPORTS void mag_and_ang(InputArray src,OutputArray dst_mag,OutputArray dst_ang);

}
#endif // OPENCV_CUST_MAG_AND_ANG_H
