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
     */
    int Open() override {};
    
    int Close() override {};
    int Read(void *buf, size_t len) override {};
    int Write(void *buf, size_t len) override {};
};


#endif