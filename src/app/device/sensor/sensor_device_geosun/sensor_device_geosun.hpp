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
#include "mongoose.h"

#include <thread>


#define SENSOR_DEVICE_GEOSUN_DEBUG_EN               (0)     /**< POS 调试打印开关 */

#define GEOSUN_RAW_DATA_BUF_SIZE                    (1024)  /**< 原始数据buf大小 */

/**
 * @brief POS设备结构体
 * @note 存放POS设备Net相关参数
 */
typedef struct GeosunDeviceType_t {
    struct mg_mgr mgr;                      /**< Mongoose 句柄 */
    struct mg_connection *connect;          /**< Mongoose 连接句柄 */
    struct mg_connection *peerConnect;      /**< Mongoose 对端连接句柄 */
    std::string ip;                         /**< 设备IP */
    std::string port;                       /**< 设备Port */
}GeosunDeviceType_t; 

/**
 * @brief POS数据包结构体
 */
typedef struct GeosunDataType_t {
   char rawData[GEOSUN_RAW_DATA_BUF_SIZE];   /**< 原始数据 */
   size_t len;                              /**< 数据长度 */
}GeosunDataType_t;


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
    /**
     * @brief Geosun Mongoose轮询线程
     */
    void GeosunMongoosePollThread(void);

    /**
     * @brief POS Mongoose事件处理函数
     * @param [in] c: 连接对象句柄
     * @param [in] ev: 事件类型
     * @param [in] ev_data: 事件相关数据
     * @param [in] fn_data: 用户指针
     */
    static void GeosunMgHandler(struct mg_connection *c, int ev, void *ev_data, void *fn_data);


private:
    GeosunDeviceType_t device_;             /**< POS 设备结构体 */

    std::thread *GeosunMongoosePoll_;       /**< POS Mongoose轮询线程句柄 */
    bool GeosunMongoosePollQuite_;          /**< POS Mongoose轮询线程退出标志 */

};


#endif