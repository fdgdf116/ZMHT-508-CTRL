/**
 * @file    sensor_device.hpp
 * @brief   传感器设备类接口文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#ifndef SENSOR_DEVICE_HPP_
#define SENSOR_DEVICE_HPP_

#include <memory>

#include "device.hpp"



class SensorDevice : public Device {
public:

    SensorDevice() {
        type = DEVICE_SENOR;
    };

    virtual ~SensorDevice() {};
};



#endif