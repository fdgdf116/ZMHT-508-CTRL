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
#include <sstream>
#include <iomanip>

#define FW_LOG_ZLOG_ENABLE          (1)     /**< 使用zlog作为固件日志模块开关 */

#if (!FW_LOG_ZLOG_ENABLE)
#define FWLOG_INFO(format, ...)     fprintf(stdout, "[INFO] %s:%d " format "\n", __func__, __LINE__, ##__VA_ARGS__)
#define FWLOG_WARN(format, ...)     fprintf(stdout, "[WARN] %s:%d " format "\n", __func__, __LINE__, ##__VA_ARGS__)
#define FWLOG_ERROR(format, ...)    fprintf(stdout, "[ERROR] %s:%d " format "\n", __func__, __LINE__, ##__VA_ARGS__)
#define FWLOG_DEBUG(format, ...)    fprintf(stdout, "[DEBUG] %s:%d " format "\n", __func__, __LINE__, ##__VA_ARGS__)

#define FWLOG_INFO_HEX(buffer, len)     do { \
    fprintf(stdout, "[INFO] %s:%d HEX[%zu]: ", __func__, __LINE__, (size_t)(len)); \
    for (size_t i = 0; i < (size_t)(len); i++) { \
        fprintf(stdout, "%02X ", ((const unsigned char*)(buffer))[i]); \
    } \
    fprintf(stdout, "\n"); \
} while(0)

#define FWLOG_WARN_HEX(buffer, len)     do { \
    fprintf(stdout, "[WARN] %s:%d HEX[%zu]: ", __func__, __LINE__, (size_t)(len)); \
    for (size_t i = 0; i < (size_t)(len); i++) { \
        fprintf(stdout, "%02X ", ((const unsigned char*)(buffer))[i]); \
    } \
    fprintf(stdout, "\n"); \
} while(0)

#define FWLOG_ERROR_HEX(buffer, len)    do { \
    fprintf(stdout, "[ERROR] %s:%d HEX[%zu]: ", __func__, __LINE__, (size_t)(len)); \
    for (size_t i = 0; i < (size_t)(len); i++) { \
        fprintf(stdout, "%02X ", ((const unsigned char*)(buffer))[i]); \
    } \
    fprintf(stdout, "\n"); \
} while(0)

#define FWLOG_DEBUG_HEX(buffer, len)    do { \
    fprintf(stdout, "[DEBUG] %s:%d HEX[%zu]: ", __func__, __LINE__, (size_t)(len)); \
    for (size_t i = 0; i < (size_t)(len); i++) { \
        fprintf(stdout, "%02X ", ((const unsigned char*)(buffer))[i]); \
    } \
    fprintf(stdout, "\n"); \
} while(0)

#else

#include "zlog/zlog.h"
#include "u_single.h"

/**
 * @todo 这些参数需要根据实际设备路径来定
 */
#define FWLOG_ZLOG_CONF_FILE        "../config/OtherConfig/zlog.conf"       /**< zlog配置文件路径 */
#define FWLOG_FILE_SAVE_NAME        "fwlog"                                 /**< zlog日志文件名称 */
#define FWLOG_FILE_SAVE_PATH        "./log"                                 /**< zlog日志文件路径 */

/**
 * @brief 日志等级枚举
 */
typedef enum FwLogLevelType_e {
    FW_LOG_LEVEL_DEBUG = 0,
    FW_LOG_LEVEL_INFO,
    FW_LOG_LEVEL_WARN,
    FW_LOG_LEVEL_ERROR,
}FwLogLevelType_e;

class FWLog 
{
public:

    /**
     * @brief 构造函数
     */
    FWLog();

    /**
     * @brief 析构函数
     */
    ~FWLog();

    /**
     * @brief 固件日志初始化
     * @return bool
     * @retval ture: 成功
     * @retval false: 失败
     */
    bool FWLogInit();


private:

    /**
     * @brief 重写配置文件
     * @note 重新向指定路径文件写入默认日志参数
     * @param [in] configPath: 日志路径
     * @return bool
     * @retval ture: 成功
     * @retval false: 失败
     */
    bool FWLogReloadConfig(const char *configPath);

    DECLARE_SINGLETON(FWLog)
};

#define FWLOG_INFO(format, ...)     dzlog_info(format, ##__VA_ARGS__) 
#define FWLOG_WARN(format, ...)     dzlog_warn(format, ##__VA_ARGS__)
#define FWLOG_ERROR(format, ...)    dzlog_error(format, ##__VA_ARGS__)
#define FWLOG_DEBUG(format, ...)    dzlog_debug(format, ##__VA_ARGS__)


#define FWLOG_INFO_HEX(buffer, len) \
    do { \
        std::stringstream ss; \
        ss << std::hex << std::setfill('0'); \
        for (size_t i = 0; i < (size_t)(len); ++i) { \
            ss << std::setw(2) << static_cast<int>(static_cast<uint8_t>((buffer)[i])) << " "; \
            if (((i + 1) % 16) == 0) ss << "\n"; \
        } \
        dzlog_info("%s", ss.str().c_str()); \
    } while(0)

#define FWLOG_WARN_HEX(buffer, len) \
    do { \
        std::stringstream ss; \
        ss << std::hex << std::setfill('0'); \
        for (size_t i = 0; i < (size_t)(len); ++i) { \
            ss << std::setw(2) << static_cast<int>(static_cast<uint8_t>((buffer)[i])) << " "; \
            if (((i + 1) % 16) == 0) ss << "\n"; \
        } \
        dzlog_warn("%s", ss.str().c_str()); \
    } while(0)

#define FWLOG_ERROR_HEX(buffer, len) \
    do { \
        std::stringstream ss; \
        ss << std::hex << std::setfill('0'); \
        for (size_t i = 0; i < (size_t)(len); ++i) { \
            ss << std::setw(2) << static_cast<int>(static_cast<uint8_t>((buffer)[i])) << " "; \
            if (((i + 1) % 16) == 0) ss << "\n"; \
        } \
        dzlog_error("%s", ss.str().c_str()); \
    } while(0)

#define FWLOG_DEBUG_HEX(buffer, len) \
    do { \
        std::stringstream ss; \
        ss << std::hex << std::setfill('0'); \
        for (size_t i = 0; i < (size_t)(len); ++i) { \
            ss << std::setw(2) << static_cast<int>(static_cast<uint8_t>((buffer)[i])) << " "; \
            if (((i + 1) % 16) == 0) ss << "\n"; \
        } \
        dzlog_debug("%s", ss.str().c_str()); \
    } while(0)


#endif


#endif