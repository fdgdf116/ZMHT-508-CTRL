/**
 * @file    device.hpp
 * @brief   设备类接口文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#ifndef DEVICE_HPP_
#define DEVICE_HPP_

#include <unistd.h>
#include <string>

/**
 * @brief 设备类型枚举
 */
typedef enum DeviceType_e {
    DEVICE_SENOR = 0,           /**< 传感器类型设备 */
    DEVICE_COMPUTE,             /**< 计算机类型设备 */
    DEVICE_COMM,                /**< 通信类型设备 */

    DEVICE_UNKNOW,              /**< 未知类型 */
} DeviceType_e;


class Device {
public:
    virtual int Open() = 0;
    virtual int Read(void *buf, size_t len) = 0;
    virtual int Write(void *buf, size_t len) = 0;
    virtual int Close() = 0;

protected:
    std::string model;                  /**< 型号 */
    std::string manufacturer;           /**< 厂家 */
    std::string version;                /**< 版本 */
    std::string sn;                     /**< SN */
    DeviceType_e type;                  /**< 设备类型 */
};

#endif