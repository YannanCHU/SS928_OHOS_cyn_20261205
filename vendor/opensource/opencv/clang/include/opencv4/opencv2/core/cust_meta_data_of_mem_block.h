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

#ifndef OPENCV_META_DATA_OF_MEM_BLOCK_H
#define OPENCV_META_DATA_OF_MEM_BLOCK_H

#include <string>
#include "opencv2/core/cvdef.h"

namespace cust {
namespace memory {
namespace mpp {
namespace mmz {

// 这里存放的是MPP的MMZ内存块专用的元数据
class meta_data_of_mem_block {
public:
  //物理地址
  meta_data_of_mem_block(unsigned int len, const char *mmb = nullptr,
                         const char *zone = nullptr);
  ~meta_data_of_mem_block();
  ::std::string txt;
public:
  // 输出
  void *phys_addr; // 物理地址
  void *virt_addr; // 虚拟地址
  unsigned int len; // 字节数
private:
  // 输入
  const char *mmb;
  const char *zone;

private:
  // 配置
  bool need_free = false;
};

} // namespace mmz
} // namespace mpp
} // namespace memory
// 这是一个集查询和设置为一体的enable控制函数
// operation=0表示查询
// operation=1表示设置enable为true
// operation=-1表示设置enable为false
// enable控制函数的存在意义是在运行期间，不用重启程序就能够禁用和启用优化。
// 这样我们才可以编写一个程序：这个程序能够对比优化前后的效果。
CV_EXPORTS bool enable(int operation=0);
} // namespace cust

#endif // OPENCV_META_DATA_OF_MEM_BLOCK_H
