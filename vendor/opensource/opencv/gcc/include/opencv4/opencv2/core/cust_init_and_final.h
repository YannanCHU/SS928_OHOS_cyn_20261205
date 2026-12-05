//
// Created by hf on 2025/6/5.
//

#ifndef OPENCV_CUST_INIT_AND_FINAL_H
#define OPENCV_CUST_INIT_AND_FINAL_H

#include "opencv2/core/cvdef.h"


namespace cust::mpp::ive{
  // 用来表示初始化工作，有没有完成
  CV_EXPORTS bool inited();
}

#endif // OPENCV_CUST_INIT_AND_FINAL_H
