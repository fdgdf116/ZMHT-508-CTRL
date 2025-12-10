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

#define GEOSUN_POS_TYPE_NAME                  "Geosun_Pos"          /**< 际上惯导类型名称 */


class SensorDevice : public Device {
public:

    SensorDevice() {
        type = DEVICE_SENOR;
    };

    virtual ~SensorDevice() {};
};

typedef std::shared_ptr<SensorDevice> SensorDeviceSharedPtr;

/**
 * @brief 创建传感器类型设备
 * @param [in] type: 传感器设备类型
 * @return 返回传感器类型设备指针，失败返回nullptr
 */
SensorDeviceSharedPtr CreateSensorDevice(std::string &type);



#endif