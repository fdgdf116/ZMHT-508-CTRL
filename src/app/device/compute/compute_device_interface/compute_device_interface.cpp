/**
 * @file    compute_device_interface.cpp
 * @brief   接口板设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#include "compute_device_interface.hpp"
#include "Uart_protocol.h"

#include <thread>
#include <chrono>


#define COMPUTE_DEV_INTERFACE_BAUD                              (115200)    /**< 接口板设备串口波特率 */

/**
 * @brief 构造函数
 */
ComputeDeviceInterface::ComputeDeviceInterface()
{
    manufacturer = "ZMVision Technology";
    model = "Interface Board";
    version = "";
    sn = "";
    status = DEVICE_STATUS_UNKNOW;
    
}

/**
 * @brief 析构函数
 */
ComputeDeviceInterface::~ComputeDeviceInterface()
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
int ComputeDeviceInterface::Open()
{
    int ret = FW_SUCCESS;

    do {

        FWLOG_INFO("Start init compute device Interface Resources.");
        InterFace_Protocol::GetInstance()->init(COMPUTE_DEV_INTERFACE_BAUD);
        
        // 等待初始化完成
        std::this_thread::sleep_for(std::chrono::seconds(1));

        status = DEVICE_STATUS_NORMAL;

    } while (0);

    return ret;
}


/**
 * @brief Close()
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceInterface::Close()
{
    FWLOG_INFO("Start release compute device Save Resources.");
    return 0;
}

/**
 * @brief Read()
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceInterface::Read(void *buf, size_t len, int timeout)
{
    FWLOG_WARN("No support Read");
    return 0;
}

/**
 * @brief Write()
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceInterface::Write(void *buf, size_t len, int timeout)
{
    FWLOG_WARN("No support Write");
    return 0;
}

/**
 * @brief Ctrl()
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceInterface::Ctrl(uint8_t cmd, void *argv, int len)
{
    FWLOG_WARN("No support Ctrl");
    return 0;
}