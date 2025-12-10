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
#include <memory>

/**
 * @brief 设备类型枚举
 */
typedef enum DeviceType_e {
    DEVICE_SENOR        = 0x00,     /**< 传感器类型设备 */
    DEVICE_COMPUTE      = 0x01,     /**< 计算机类型设备 */
    DEVICE_COMM         = 0x02,     /**< 通信类型设备 */

    DEVICE_UNKNOW       = 0xff,     /**< 未知类型 */
} DeviceType_e;

/**
 * @brief 设备状态枚举
 * @note 当前仅用于设备初始化后，标识当前设备初始化是否正常
 */
typedef enum DeviceStatusType_e {
    DEVICE_STATUS_UNKNOW = 0,       /**< 未知状态 */
    DEVICE_STATUS_NORMAL,           /**< 正常 */
    DEVICE_STATUS_ERROR,            /**< 异常 */
} DeviceStatusType_e;

class Device {
public:

    /* 虚函数 */
    virtual int Open() = 0;
    virtual int Read(void *buf, size_t len, int timeout) = 0;
    virtual int Write(void *buf, size_t len, int timeout) = 0;
    virtual int Close() = 0;
    virtual int Ctrl(uint8_t cmd, void *argv, int len) = 0;

    /**
     * @brief 获取型号字符串
     * @return string, 设备型号
     */
    std::string GetModel() const { return model; };

    /**
     * @brief 获取厂家字符串
     * @return string, 设备厂家
     */
    std::string GetManufacturer() const { return manufacturer; };

    /**
     * @brief 获取版本字符串
     * @return string, 设备版本
     */
    std::string GetVersion() const { return version; };

    /**
     * @brief 获取SN字符串
     * @return string, 设备SN
     */
    std::string GetSn() const { return sn; };

    /**
     * @brief 获取设备状态枚举
     * @return DeviceStatusType_e, 设备状态枚举
     */
    DeviceStatusType_e GetDeviceStatus() const { return status; };


    /**
     * @brief 获取设备状态字符串
     * @return std::string, 设备状态字符串
     */
    std::string GetDeviceStatusString() const 
    {
        switch (status) {
            case DEVICE_STATUS_NORMAL:  return "Device status normal";
            case DEVICE_STATUS_ERROR:   return "Device status error";
            case DEVICE_STATUS_UNKNOW: 
            default:                    return "Device status unknow";
        }
    };

protected:
    std::string model;                  /**< 型号 */
    std::string manufacturer;           /**< 厂家 */
    std::string version;                /**< 版本 */
    std::string sn;                     /**< SN */
    DeviceType_e type;                  /**< 设备类型 */
    DeviceStatusType_e status;          /**< 设备状态 */
};


typedef std::shared_ptr<Device> DeviceSharedPtr;

/**
 * @brief 创建设备
 * @param [in] type: 设备类型
 * @param [in] name: 设备名称
 * @return 返回计算机类型设备指针，失败返回nullptr
 */
DeviceSharedPtr CreateDevice(DeviceType_e type, std::string &name);


#endif