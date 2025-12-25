/**
 * @file    compute_device_ctrl.cpp
 * @brief   主控板设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#include "compute_device_ctrl.hpp"


#include <thread>
#include <chrono>


/**
 * @brief 构造函数
 */
ComputeDeviceCtrl::ComputeDeviceCtrl()
{
    manufacturer = "ZMVision Technology";
    model = "Master Ctrl Board";
    version = "";
    sn = "";
    status = DEVICE_STATUS_UNKNOW;
    
}

/**
 * @brief 析构函数
 */
ComputeDeviceCtrl::~ComputeDeviceCtrl()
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
int ComputeDeviceCtrl::Open()
{
    int ret = FW_SUCCESS;

    do {

        FWLOG_INFO("Start init compute device Master Ctrl Resources.");
     

        status = DEVICE_STATUS_NORMAL;

    } while (0);

    return ret;
}


/**
 * @brief Close()
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceCtrl::Close()
{
    FWLOG_INFO("Start release compute device Master Ctrl Resources.");
    return 0;
}

/**
 * @brief Read()
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceCtrl::Read(void *buf, size_t len, int timeout)
{
    FWLOG_WARN("No support Read");
    return 0;
}

/**
 * @brief Write()
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceCtrl::Write(void *buf, size_t len, int timeout)
{
    FWLOG_WARN("No support Write");
    return 0;
}

/**
 * @brief Ctrl()
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceCtrl::Ctrl(uint8_t cmd, void *argv, int len)
{
    FWLOG_WARN("No support Ctrl");
    return 0;
}
