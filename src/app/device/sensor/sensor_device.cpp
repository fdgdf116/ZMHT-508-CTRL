#include "sensor_device.hpp"

#include "sensor_device_geosun.hpp"


/**
 * @brief 创建传感器类型设备
 * @param [in] type: 传感器设备类型
 * @return 返回传感器类型设备指针，失败返回nullptr
 */
SensorDeviceSharedPtr CreateSensorDevice(std::string &type)
{
    SensorDeviceSharedPtr sensorDevice;

    do {
        if (type == GEOSUN_POS_TYPE_NAME) {
            sensorDevice = std::make_shared<SensorDeviceGeosun>();
        } else {
            ;
        }

        if (sensorDevice) {
            break;
        } else {
            ;
        }

        sensorDevice = nullptr;

    } while (0);

    return sensorDevice;
}