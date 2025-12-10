/**
 * @file    comm_device_upper.hpp
 * @brief   上位机设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#ifndef COMM_DEVICE_UPPER_HPP_
#define COMM_DEVICE_UPPER_HPP_

#include "comm_device.hpp"

#include "app_config.h"
#include "net_main.h"

class CommDeviceUpper : public CommDevice {
public:
    /**
     * @brief 构造函数
     */
    CommDeviceUpper();

    /**
     * @brief 析构函数
     */
    ~CommDeviceUpper();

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