/**
 * @file    compute_device_ai.hpp
 * @brief   AI板设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#ifndef COMPUTE_DEVICE_AI_HPP_
#define COMPUTE_DEVICE_AI_HPP_

#include "compute_device.hpp"

#include "app_config.h"
#include "net_main.h"

class ComputeDeviceAI : public ComputeDevice {
public:
    /**
     * @brief 构造函数
     */
    ComputeDeviceAI();

    /**
     * @brief 析构函数
     */
    ~ComputeDeviceAI();

    /**
     * @brief Open()
     * @return 参考app_config.h错误码定义
     */
    int Open() override;
    
    /**
     * @brief Close()
     * @return 参考app_config.h错误码定义
     */
    int Close() override;
    
    /**
     * @brief Read()
     * @return 参考app_config.h错误码定义
     */
    int Read(void *buf, size_t len) override;

    /**
     * @brief Write()
     * @return 参考app_config.h错误码定义
     */
    int Write(void *buf, size_t len) override;

private:
    network::NetServer *netServer_;
    TcpManager* netManager_;

};


#endif