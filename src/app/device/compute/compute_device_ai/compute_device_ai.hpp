/**
 * @file    compute_device_ai.hpp
 * @brief   AI板设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#ifndef COMPUTE_DEVICE_AI_HPP_
#define COMPUTE_DEVICE_AI_HPP_

#include "compute_device.hpp"

#include <thread>

#include "app_config.h"
#include "mongoose.h"
#include "block_queue.hpp"

/**
 * @brief 连接状态枚举
 */
typedef enum ConnStateType_e {
    CONN_STATE_DISCONNECTED,                /**< 断开连接 */
    CONN_STATE_CONNECTING,                  /**< 连接中 */
    CONN_STATE_CONNECTED,                   /**< 已连接 */
    CONN_STATE_RECONNECTING,                /**< 重新连接 */
}ConnStateType_e;

/**
 * @brief AI板设备结构体
 * @note 存放AI板Net相关参数
 */
typedef struct AIDeviceType_t {
    struct mg_mgr mgr;                      /**< Mongoose 句柄 */
    struct mg_connection *connect;          /**< Mongoose 连接句柄 */
    std::string ip;                         /**< 设备IP */
    std::string port;                       /**< 设备Port */
    ConnStateType_e connState;              /**< 连接状态 */
}AIDeviceType_t; 


class ComputeDeviceAI : public ComputeDevice {
public:
    /**
     * @brief 构造函数
     */
    ComputeDeviceAI();

    /**
     * @brief 析构函数
     */
    ~ComputeDeviceAI();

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

    /**
     * @brief 写入协议数据
     * @param [in] data: 协议数据
     * @return 参考app_config.h错误码定义
     */
    int SetProtocolData(UpperDataProtocolType_t &data);
    
private:

    /**
     * @brief AI板Mongoose轮询线程
     */
    void AiMongoosePollThread(void);

    /**
     * @brief AI板Mongoose事件处理函数
     * @param [in] c: 连接对象句柄
     * @param [in] ev: 事件类型
     * @param [in] ev_data: 事件相关数据
     * @param [in] fn_data: 用户指针
     */
    static void AiMgHandler(struct mg_connection *c, int ev, void *ev_data, void *fn_data);

private:
    AIDeviceType_t device_;                 /**< AI板设备结构体 */

    std::thread *AiMongoosePoll_;           /**< AI板Mongoose轮询线程句柄 */
    bool AiMongoosePollQuite_;              /**< AI板Mongoose轮询线程退出标志 */
};


#endif