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

#ifndef OPENCV_CUST_INIT_AND_FINAL_H
#define OPENCV_CUST_INIT_AND_FINAL_H

#include "opencv2/core/cvdef.h"

namespace cust::mpp::ive{
  // 用来表示初始化工作，有没有完成
  CV_EXPORTS bool inited();
}

#endif // OPENCV_CUST_INIT_AND_FINAL_H