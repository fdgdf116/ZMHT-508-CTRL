/**
 * @file    comm_device.hpp
 * @brief   通信设备类接口文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#ifndef COMM_DEVICE_HPP_
#define COMM_DEVICE_HPP_

#include <memory>

#include "device.hpp"

/**
 * @brief 通信类型设备基类
 */
class CommDevice : public Device {
public:

    /**
     * @brief 通信类型设备控制命令
     */
    typedef enum CommDeviceCtrlCmd_e {
        COMM_DEVICE_CMD_CLEAR_DMA_SEND_QUE = 0, /**< 清空DMA发送队列 */

    } CommDeviceCtrlCmd_e;

    CommDevice() {
        type = DEVICE_COMM;
    };

    virtual ~CommDevice() {};
};


#endif