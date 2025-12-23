/**
 * @file    fw_log.cpp
 * @brief   固件日志
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#include <string>
#include <stdlib.h>
#include <sstream>
#include <iomanip>

#include "fw_log.hpp"
#include "file_operation.hpp"

#if (FW_LOG_ZLOG_ENABLE)

/**
 * @brief 构造函数
 */
FWLog::FWLog()
{

}

/**
 * @brief 析构函数
 */
FWLog::~FWLog()
{
    zlog_fini();
}

/**
 * @brief 固件日志初始化
 * @return bool
 * @retval ture: 成功
 * @retval false: 失败
 */
bool FWLog::FWLogInit()
{
    bool ret = true;

    do {
        if (!fileExists(FWLOG_ZLOG_CONF_FILE)) {
            ret = FWLogReloadConfig(FWLOG_ZLOG_CONF_FILE);
            if (!ret) {
                ret = false;
                break;
            }
            
            ret = CreateFolder(FWLOG_FILE_SAVE_PATH);
            if (!ret) {
                ret = false;
                break;
            }
        } else {
            fprintf(stderr, "Zlog conf is exists, do not reload config\r\n");
            ;
        }

        int rc = dzlog_init(FWLOG_ZLOG_CONF_FILE, "default");
        if (rc) {
            fprintf(stderr, "FWLogInit dzlog_init failed, please check file %s.\n", FWLOG_ZLOG_CONF_FILE);
            ret = false;
            break;
        }

    } while (0);

    return ret;
}


/**
 * @brief 固件日志输出
 * @param [in] level: 日志等级
 * @param [in] format: 格式化字符串r
 */
void FWLog::FWLogOut(FwLogLevelType_e level, const char *format, ...)
{
    va_list args;
    va_start(args, format);

    switch (level) {
        case FW_LOG_LEVEL_DEBUG:    vdzlog_debug(format, args); break;
        case FW_LOG_LEVEL_INFO:     vdzlog_info (format, args); break;
        case FW_LOG_LEVEL_WARN:     vdzlog_warn (format, args); break;
        case FW_LOG_LEVEL_ERROR:    vdzlog_error(format, args); break;
        default:                    vdzlog_info (format, args); break;
    }
    va_end(args);
}


/**
 * @brief 固件日志十六进制输出
 * @param [in] level: 日志等级
 * @param [in] buffer: 数据指针
 * @param [in] len: 数据长度
 */
void FWLog::FWLogOutHex(FwLogLevelType_e level, const char *buffer, size_t len)
{
    std::stringstream ss;
    ss << std::hex << std::setfill('0');
    
    for (size_t i = 0; i < len; i++) {
        ss << std::setw(2) << static_cast<int>(static_cast<uint8_t>(buffer[i])) << " ";
    }
    
    FWLogOut(level, "%s", ss.str().c_str());
}

/**
 * @brief 重写配置文件
 * @note 重新向指定路径文件写入默认日志参数
 * @param [in] configPath: 日志路径
 * @return bool
 * @retval ture: 成功
 * @retval false: 失败
 */
bool FWLog::FWLogReloadConfig(const char *configPath)
{
    bool ret = true;
    char config[1024];
    std::string path = FWLOG_FILE_SAVE_PATH + std::string("/") + FWLOG_FILE_SAVE_NAME;
    std::string name = FWLOG_FILE_SAVE_NAME;

    do {

        if (!configPath) {
            fprintf(stderr, "FWLogReloadConfig invalid param!\r\n");
            ret = false;
            break;
        }

        snprintf(config, sizeof(config),
            "[formats]\n"
            "simple = \"[%%d:%%ms] [%%V] %%f line:%%L %%U: %%m%%n\"\n"
            "\n"
            "[rules]\n"
            "*.*    >stdout; simple\n"
            "*.*    \"%s.log\", 1MB * 10 ~ \"%s.log.#r\"; simple\n",
            path.c_str(), name.c_str()
        );


        FILE *fp = fopen(configPath, "w");
        if (!fp) {
            fprintf(stderr, "FWLogReloadConfig fopen %s failed!", configPath);
            ret = false;
            break;
        }

        fwrite(config, strlen(config), 1, fp);

        if (fp) {
            fclose(fp);
        }

        fprintf(stderr, "FWLogReloadConfig success!\r\n");

    } while (0);

    return ret;
}

IMPLEMENT_SINGLETON(FWLog)

#endif