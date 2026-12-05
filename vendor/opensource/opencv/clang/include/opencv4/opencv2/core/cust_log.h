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

#ifndef INC_CUST_LOG_H
#define INC_CUST_LOG_H
#define SPDLOG_HEADER_ONLY
#include "spdlog/sinks/basic_file_sink.h"    // 文件输出
#include "spdlog/sinks/stdout_color_sinks.h" // 控制台输出
#include "spdlog/spdlog.h"
#include "spdlog/stopwatch.h"
#include "opencv2/core/cvdef.h"
namespace cust {
// 创建csv格式的日志文件
using t_logger = ::std::shared_ptr<spdlog::logger>;
CV_EXPORTS t_logger csv_logger();
} // namespace cust

#define CUST_LOGGER_INFO(...)                                                  \
  SPDLOG_LOGGER_INFO(::cust::csv_logger(), __VA_ARGS__);                       \
  ::cust::csv_logger()->flush();                                               \
  //::spdlog::shutdown();

#define CUST_LOGGER_WARN(...)                                                  \
  SPDLOG_LOGGER_WARN(::cust::csv_logger(), __VA_ARGS__)
#define CUST_LOGGER_ERROR(...)                                                 \
  SPDLOG_LOGGER_ERROR(::cust::csv_logger(), __VA_ARGS__);                      \
  ::cust::csv_logger()->flush();                                               \

#define CUST_LOGGER_TRACE(...)                                                 \
  SPDLOG_LOGGER_TRACE(::cust::csv_logger(), __VA_ARGS__);                      \
  ::cust::csv_logger()->flush();

#define CUST_LOGGER_DEBUG(...)                                                 \
  SPDLOG_LOGGER_DEBUG(::cust::csv_logger(), __VA_ARGS__);                      \
  ::cust::csv_logger()->flush();

#define CUST_LOGGER_CRITICAL(...)                                              \
  SPDLOG_LOGGER_CRITICAL(::cust::csv_logger(), __VA_ARGS__);                   \
  ::cust::csv_logger()->flush();

#endif // INC_3_日志的使用_CUST_LOG_H