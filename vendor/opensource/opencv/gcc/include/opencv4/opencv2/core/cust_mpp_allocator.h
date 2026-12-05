//
// Created by hf on 2025/6/5.
//

#ifndef OPENCV_CUST_MPP_ALLOCATOR_H
#define OPENCV_CUST_MPP_ALLOCATOR_H
// #include "opencv2/core/cust_meta_data_of_mem_block.h"
// #include "opencv2/core/cust_log.h"
// #include <ss_mpi_ive.h>

namespace cust {
namespace mpp {
namespace mmz {
using namespace cv;
class allocator_for_mmz : public ::cv::MatAllocator {
private:
  // 以下这两个方法负责内存的申请和释放
  static uchar* alloc(size_t total);
  static void free(uchar* pData);
public:
  //以下是构造函数，负责把此前的分配器保存起来
  allocator_for_mmz();
  // 重写的第一个API函数:用来向上层分配内存空间
  UMatData *allocate(int dims, const int *sizes, int type, void *data0,
                     size_t *step, AccessFlag flags,
                     UMatUsageFlags usageFlags) const override;
  // 重写的第二个API函数:用来满足上层的内存释放请求
  void deallocate(UMatData *u) const override;
  // 这是三个参数的内存申请函数，到底是干啥的不知道
  bool allocate(UMatData *data, AccessFlag accessflags,
                UMatUsageFlags usageFlags) const override;

private:
  // 以下这个用来保存原来的分配器
  MatAllocator *std_allocator;
};

// 这个用来初始化和终结化
// 初始化的目的就是使能
// 终结化的目的就是禁用
class init_and_final {
private:
  allocator_for_mmz custom_allocator;
public:
  init_and_final();
  ~init_and_final();
};


} // namespace mmz
} // namespace mpp
} // namespace cust

namespace cv{
  CV_EXPORTS std::shared_ptr<cust::memory::mpp::mmz::meta_data_of_mem_block> cust_mpp_get_meta_data(InputArray data);
}

#endif // OPENCV_CUST_MPP_ALLOCATOR_H
