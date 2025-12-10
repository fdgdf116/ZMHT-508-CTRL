/**
 * @file    fw_log.hpp
 * @brief   固件日志
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#ifndef FW_LOG_HPP_
#define FW_LOG_HPP_

#include <cerrno>
#include <cstring>

// TODO: 暂时使用fprintf替代，后续使用zlog完善
#define FWLOG_INFO(format, ...)     fprintf(stdout, "%s:%s:%s [INFO] " format "\n", __FILE__, __func__, __LINE__, ##__VA_ARGS__);
#define FWLOG_WARN(format, ...)     fprintf(stdout, "%s:%s:%s [WARN] " format "\n", __FILE__, __func__, __LINE__, ##__VA_ARGS__);
#define FWLOG_ERROR(format, ...)    fprintf(stdout, "%s:%s:%s [ERROR] " format "\n",__FILE__, __func__, __LINE__,  ##__VA_ARGS__);
#define FWLOG_DEBUG(format, ...)    fprintf(stdout, "%s:%s:%s [DEBUG] " format "\n", __FILE__, __func__, __LINE__, ##__VA_ARGS__);


#endif