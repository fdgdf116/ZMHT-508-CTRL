/**
 * @file    compute_device_interface.hpp
 * @brief   接口板设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#ifndef COMPUTE_DEVICE_INTERFACE_HPP_
#define COMPUTE_DEVICE_INTERFACE_HPP_

#include "compute_device.hpp"

#include "app_config.h"


class ComputeDeviceInterface : public ComputeDevice {
public:
    /**
     * @brief 构造函数
     */
    ComputeDeviceInterface();

    /**
     * @brief 析构函数
     */
    ~ComputeDeviceInterface();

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
     * @param [out] buf: 读取数据缓冲区
     * @param [in] len: 缓冲区大小
     * @return 参考app_config.h错误码定义
     */
    int Read(void *buf, size_t len, int timeout) override;

    /**
     * @brief Write()
     * @param [in] buf: 写入数据缓冲区
     * @param [in] len: 缓冲区大小
     * @return 参考app_config.h错误码定义
     */
    int Write(void *buf, size_t len, int timeout) override;

    /**
     * @brief Ctrl()
     * @return 参考app_config.h错误码定义
     */
    int Ctrl(uint8_t cmd, void *argv, int len) override;

private:
    
};


#endif