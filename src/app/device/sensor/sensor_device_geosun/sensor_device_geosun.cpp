/**
 * @file    sensor_device_geosun.cpp
 * @brief   际上导航传感器设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */


#include "sensor_device_geosun.hpp"



/**
 * @brief 构造函数
 */
SensorDeviceGeosun::SensorDeviceGeosun()
{
    manufacturer = "Geosun";
    model = "gSpin310";
    version = "";
    sn = "";
    type = DEVICE_SENOR;
}

/**
 * @brief 析构函数
 */
SensorDeviceGeosun::~SensorDeviceGeosun()
{
    manufacturer.clear();
    model.clear();
    version.clear();
    sn.clear();
    type = DEVICE_UNKNOW;
}


