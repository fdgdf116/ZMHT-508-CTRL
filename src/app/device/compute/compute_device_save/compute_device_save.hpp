/**
 * @file    compute_device_save.hpp
 * @brief   存储板设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#ifndef COMPUTE_DEVICE_SAVE_HPP_
#define COMPUTE_DEVICE_SAVE_HPP_

#include "compute_device.hpp"

#include "app_config.h"
#include "net_main.h"

class ComputeDeviceSave : public ComputeDevice {
public:
    /**
     * @brief 构造函数
     */
    ComputeDeviceSave();

    /**
     * @brief 析构函数
     */
    ~ComputeDeviceSave();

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
    TcpManager* netManager_;                            /**< 网络管理句柄 */
};


#endif