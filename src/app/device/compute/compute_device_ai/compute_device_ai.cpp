/**
 * @file    compute_device_ai.cpp
 * @brief   AI板设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#include "compute_device_ai.hpp"

#include <thread>
#include <chrono>

/**
 * @brief 构造函数
 */
ComputeDeviceAI::ComputeDeviceAI()
{
    manufacturer = "ZMVision Technology";
    model = "AI Board";
    version = "";
    sn = "";
    status = DEVICE_STATUS_UNKNOW;
    type = DEVICE_COMPUTE;
    
}

/**
 * @brief 析构函数
 */
ComputeDeviceAI::~ComputeDeviceAI()
{
    manufacturer.clear();
    model.clear();
    version.clear();
    sn.clear();
    status = DEVICE_STATUS_UNKNOW;
}

/**
 * @brief Open()
 */
int ComputeDeviceAI::Open()
{
    int ret = FW_SUCCESS;

    do {

        FWLOG_INFO("Start init compute device AI Resources.");
      
        status = DEVICE_STATUS_NORMAL;

    } while (0);

    return ret;
}


/**
 * @brief Close()
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceAI::Close()
{
    FWLOG_INFO("Start release compute device AI Resources.");

   
    return 0;
}

/**
 * @brief Read()
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceAI::Read(void *buf, size_t len, int timeout)
{
    FWLOG_WARN("No support Read");
    return 0;
}

/**
 * @brief Write()
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceAI::Write(void *buf, size_t len, int timeout)
{
    FWLOG_WARN("No support Write");
    return 0;
}

/**
 * @brief Ctrl()
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceAI::Ctrl(uint8_t cmd, void *argv, int len)
{
    FWLOG_WARN("No support Ctrl");
    return 0;
}