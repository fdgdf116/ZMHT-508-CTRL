/**
 * @file    comm_device_upper.cpp
 * @brief   上位机设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#include "comm_device_upper.hpp"

#include <thread>
#include <chrono>

/**
 * @brief 构造函数
 */
CommDeviceUpper::CommDeviceUpper()
{
    manufacturer = "ZMVision Technology";
    model = "TeleCtrlWgt";
    version = "";
    sn = "";
    status = DEVICE_STATUS_UNKNOW;
    
}

/**
 * @brief 析构函数
 */
CommDeviceUpper::~CommDeviceUpper()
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
int CommDeviceUpper::Open()
{
    int ret = FW_SUCCESS;

    do {

        FWLOG_INFO("Start init comm device upper Resources.");
      
        status = DEVICE_STATUS_NORMAL;

    } while (0);

    return ret;
}


/**
 * @brief Close()
 * @return 参考app_config.h错误码定义
 */
int CommDeviceUpper::Close()
{
    FWLOG_INFO("Start release compute device upper Resources.");

    return 0;
}

/**
 * @brief Read()
 * @return 参考app_config.h错误码定义
 */
int CommDeviceUpper::Read(void *buf, size_t len, int timeout)
{
    FWLOG_WARN("No support Read");
    return 0;
}

/**
 * @brief Write()
 * @return 参考app_config.h错误码定义
 */
int CommDeviceUpper::Write(void *buf, size_t len, int timeout)
{
    FWLOG_WARN("No support Write");
    return 0;
}

/**
 * @brief Ctrl()
 * @return 参考app_config.h错误码定义
 */
int CommDeviceUpper::Ctrl(uint8_t cmd, void *argv, int len)
{
    FWLOG_WARN("No support Ctrl");
    return 0;
}