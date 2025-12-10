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


#define AI_BOARD_TYPE_NAME                  "AI_Board"          /**< AI板类型名称 */
#define SAVE_BOARD_TYPE_NAME                "Save_Board"        /**< 存储板类型名称 */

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

typedef std::shared_ptr<ComputeDevice> ComputeDeviceSharedPtr;

/**
 * @brief 创建计算机类型设备
 * @param [in] type: 计算机设备类型
 * @return 返回计算机类型设备指针，失败返回nullptr
 */
ComputeDeviceSharedPtr CreateComputeDevice(std::string &type);



#endif