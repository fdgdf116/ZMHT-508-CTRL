#ifndef MISC_TOOLS_HPP_
#define MISC_TOOLS_HPP_

#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <time.h>
#include <sys/time.h>
#include <inttypes.h> 

#include "fw_log.hpp"

#define DEVMEM_PRINT_DEBUG              (1) /**< Devmem接口调试打印开关 */


#ifndef ARRAY_SIZE
#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]))
#endif


/**
 * @brief 检查字符串是否包含指定子字符串
 * 
 * @param str 源字符串
 * @param substr 要查找的子字符串
 * @return true 包含子字符串
 * @return false 不包含子字符串
 */
inline bool StrContains(const char *str, const char *substr) 
{
    if (str == NULL || substr == NULL) {
        return false;
    }
    return strstr(str, substr) != NULL;
}




/**
 * @brief 执行devmem命令读取物理地址
 * @param [in] address: 物理地址
 * @return 读取的值
 */
inline uint32_t DevmemRead(uint64_t address) 

{
    char cmd[128];
    char buffer[128];
    uint32_t result = 0;
    
    snprintf(cmd, sizeof(cmd), "devmem 0x%016" PRIX64 " 32", address);
#if DEVMEM_PRINT_DEBUG
    FWLOG_INFO("Devmem Read cmd:%s", cmd);
#endif
    
    FILE* fp = popen(cmd, "r");
    if (fp == NULL) {
        FWLOG_ERROR("devmem read popen failed!:%s", cmd);
        return 0;
    }
    
    if (fgets(buffer, sizeof(buffer), fp) != NULL) {
        result = strtoul(buffer, NULL, 0);
    }
    
    pclose(fp);
    return result;
}

/**
 * @brief 执行devmem命令写入物理地址
 * @param [in] address: 物理地址
 * @param [in] value: 写入的值
 */
inline void DevmemWrite(uint64_t address, uint32_t value) 
{
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "devmem 0x%016" PRIX64 " 32 0x%08X", address, value);
#if DEVMEM_PRINT_DEBUG
    FWLOG_INFO("Devmem Write cmd:%s", cmd);
#endif
    int ret = system(cmd);
    if (ret != 0) {
        FWLOG_ERROR("Devmem write failed, ret:%d errno:%d:%s", ret, errno, strerror(errno));
    }
}

/**
 * @brief 写double类型数据到FPGA寄存器
 * @param [in] value: 写入的double值
 * @param [in] virtualAddr: 虚拟地址
 */
inline void WriteFpgaDouble(double value, void* virtualAddr)
{
    uint64_t u = 0;
    std::memcpy(&u, &value, sizeof(double));

    uint32_t lo = (uint32_t)(u & 0xFFFFFFFFULL);
    uint32_t hi = (uint32_t)((u >> 32) & 0xFFFFFFFFULL);

    memcpy((char *)virtualAddr + 0, &hi, sizeof(uint32_t)); // [31:0]
    memcpy((char *)virtualAddr + 4, &lo, sizeof(uint32_t)); // [63:32] 
}

/**
 * @brief 时间信息结构体
 */
typedef struct DataTimeType_t {
    int year;           /**< 年份，如 2026 */
    int month;          /**< 月份，1-12 */
    int day;            /**< 日期，1-31 */
    int hour;           /**< 小时，0-23 */
    int minute;         /**< 分钟，0-59 */
    int second;         /**<  秒，0-59 */
    int millisecond;    /**< 毫秒，0-999 */
} DataTimeType_t;

/**
 * @brief 将时间结构体设置为系统时间
 * @param dt 时间结构体指针
 * @return 0:成功, -1:失败
 */
inline int SetSystemTimeFromStruct(const DataTimeType_t *dt) 
{
    struct tm tm_time = {0};
    struct timespec ts;
    
    if (dt == NULL) {
        FWLOG_ERROR("Invalid param!");
        return -1;
    }
    
    if (dt->year < 1970 || dt->month < 1 || dt->month > 12 ||
        dt->day < 1 || dt->day > 31 || dt->hour < 0 || dt->hour > 23 ||
        dt->minute < 0 || dt->minute > 59 || dt->second < 0 || dt->second > 59 ||
        dt->millisecond < 0 || dt->millisecond > 999) {
        FWLOG_ERROR("Invalid param, time is overflow!");
        return -1;
    }
    
    tm_time.tm_year = dt->year - 1900;  // 年份从1900开始
    tm_time.tm_mon  = dt->month - 1;    // 月份从0开始
    tm_time.tm_mday = dt->day;
    tm_time.tm_hour = dt->hour;
    tm_time.tm_min  = dt->minute;
    tm_time.tm_sec  = dt->second;
    tm_time.tm_isdst = -1;              // 自动判断夏令时
    
    time_t secs = mktime(&tm_time);
    if (secs == -1) {
        FWLOG_ERROR("MKtime failed!");
        return -1;
    }

    ts.tv_sec = secs;
    ts.tv_nsec = dt->millisecond * 1000000;  // 毫秒转纳秒
    
    if (clock_settime(CLOCK_REALTIME, &ts) != 0) {
        FWLOG_ERROR("clock settime failed!");
        return -1;
    }
    
    FWLOG_INFO("systime update: %04d-%02d-%02d %02d:%02d:%02d.%03d",
           dt->year, dt->month, dt->day, dt->hour, dt->minute, dt->second, dt->millisecond);
    
    return 0;
}


#endif