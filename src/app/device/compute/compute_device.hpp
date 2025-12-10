/**
 * @file    compute_device.hpp
 * @brief   计算机设备类接口文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#ifndef COMPUTE_DEVICE_HPP_
#define COMPUTE_DEVICE_HPP_

#include <memory>

#include "device.hpp"

/**
 * @brief 计算机类型设备基类
 */
class ComputeDevice : public Device {
public:

    /**
     * @brief 计算机类型设备控制命令
     */
    typedef enum ComputeDeviceCtrlCmd_e {

    } ComputeDeviceCtrlCmd_e;

    ComputeDevice() {
        type = DEVICE_COMPUTE;
    };

    virtual ~ComputeDevice() {};
};


#endif