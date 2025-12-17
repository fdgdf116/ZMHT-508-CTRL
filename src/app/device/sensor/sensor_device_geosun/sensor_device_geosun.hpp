/**
 * @file    sensor_device_geosun.hpp
 * @brief   际上导航传感器设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#ifndef SENSOR_DEVICE_GEOSUN_HPP_
#define SENSOR_DEVICE_GEOSUN_HPP_

#include "sensor_device.hpp"

#include "app_config.h"

class SensorDeviceGeosun : public SensorDevice {
public:
    /**
     * @brief 构造函数
     */
    SensorDeviceGeosun();

    /**
     * @brief 析构函数
     */
    ~SensorDeviceGeosun();

    /**
     * @brief Open()
     * @return 参考app_config.h错误码定义
     */
    int Open() override { return 0; };
    
    /**
     * @brief Close()
     * @return 参考app_config.h错误码定义
     */
    int Close() override { return 0; };
    
    /**
     * @brief Read()
     * @param [out] buf: 读取数据缓冲区
     * @param [in] len: 缓冲区大小
     * @return 参考app_config.h错误码定义
     */
    int Read(void *buf, size_t len, int timeout) override { return 0; };

    /**
     * @brief Write()
     * @param [in] buf: 写入数据缓冲区
     * @param [in] len: 缓冲区大小
     * @return 参考app_config.h错误码定义
     */
    int Write(void *buf, size_t len, int timeout) override { return 0; };

    /**
     * @brief Ctrl()
     * @return 参考app_config.h错误码定义
     */
    int Ctrl(uint8_t cmd, void *argv, int len) override { return 0; };
};


#endif