#ifndef MISC_TOOLS_HPP_
#define MISC_TOOLS_HPP_

#include <string.h>
#include <stdbool.h>
#include <stdlib.h>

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
    
    snprintf(cmd, sizeof(cmd), "devmem 0x%016X 32", address);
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

    hi = ntohl(hi);
    lo = ntohl(lo);

    memcpy((char *)virtualAddr + 0, &lo, sizeof(uint32_t)); // [31:0]
    memcpy((char *)virtualAddr + 4, &hi, sizeof(uint32_t)); // [63:32] 
}


#endif