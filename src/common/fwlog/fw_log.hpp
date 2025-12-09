/**
 * @file    fw_log.hpp
 * @brief   固件日志
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#ifndef FW_LOG_HPP_
#define FW_LOG_HPP_

// TODO: 暂时使用fprintf替代，后续使用zlog完善
#define FWLOG_INFO(format, ...)     fprintf(stdout, "[INFO] " format "\n", ##__VA_ARGS__);
#define FWLOG_WARN(format, ...)     fprintf(stdout, "[WARN] " format "\n", ##__VA_ARGS__);
#define FWLOG_ERROR(format, ...)    fprintf(stdout, "[ERROR] " format "\n", ##__VA_ARGS__);
#define FWLOG_DEBUG(format, ...)    fprintf(stdout, "[DEBUG] " format "\n", ##__VA_ARGS__);


#endif