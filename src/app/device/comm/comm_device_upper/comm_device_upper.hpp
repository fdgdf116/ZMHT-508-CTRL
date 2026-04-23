/**
 * @file    comm_device_upper.hpp
 * @brief   上位机设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#ifndef COMM_DEVICE_UPPER_HPP_
#define COMM_DEVICE_UPPER_HPP_

#include <thread>
#include <vector>
#include <queue>
#include <fstream>
#include <iostream>
#include <string>
#include <atomic>


#include "comm_device.hpp"

#include "app_config.h"
#include "mongoose.h"
#include "block_queue.hpp"

#define COMM_DEVICE_UPPER_DEBUG_EN                  (0)     /**< 上位机调试打印开关 */

#define UPPER_RAW_DATA_BUF_SIZE                     (1024)  /**< 原始数据buf大小 */
#define UPPER_RAW_DATA_QUEUE_SIZE                   (10)    /**< 原始数据队列深度 */
#define UPPER_RAW_DATA_PARSE_VECTOR_SIZE            (1024)  /**< 原始数据解析向量深度 */

#define UPPER_DATA_MIN_LEN                          (10)    /**< 上位机数据最小长度 */

#define UPPER_DMA_DATA_QUEUE_SIZE                   (10)    /**< DMA数据队列大小, DMA数据每包都是4M, 最大缓存80M */
#define UPPER_AI_DATA_QUEUE_SIZE                    (1024)   /**< AI切片数据队列大小 */
#define UPPER_CMD_DATA_QUEUE_SIZE                   (1024)  /**< 命令数据队列大小 */

#define UPPER_AI_DATA_BUF_SIZE                      (4 * 1024)  /**< AI数据Buf大小 */

/**
 * @brief 上位机设备网络配置结构体
 */
typedef struct UpperDeviceNetConfigType_t {
    struct mg_connection *connect;              /**< Mongoose 连接句柄 */
    struct mg_connection *peerConnect;          /**< Mongoose 对端连接句柄 */
    std::string port;                           /**< 监听端口 */
    struct mg_connection *wakeupConn_;              /**< wakeup管道连接 */
}UpperDeviceNetConfigType_t;


/**
 * @brief 上位机设备结构体
 * @note 存放上位机Net相关参数
 */
typedef struct UpperDeviceType_t {
    struct mg_mgr mgr;                              /**< Mongoose 句柄 */
    UpperDeviceNetConfigType_t cmdConfig;           /**< 命令端口相关配置 */
    UpperDeviceNetConfigType_t aiDataConfig;        /**< AI切片数据端口相关配置 */
    UpperDeviceNetConfigType_t interfaceDataConfig; /**< 接口板原始图像端口相关配置 */
    std::string ip;                                 /**< 设备IP */
}UpperDeviceType_t; 

/**
 * @brief 上位机数据包结构体
 */
typedef struct UpperDataType_t {
   char rawData[UPPER_RAW_DATA_BUF_SIZE];   /**< 原始数据 */
   size_t len;                              /**< 数据长度 */
}UpperDataType_t;


/**
 * @brief 上位机AI数据结构体
 */
typedef struct UpperAiDataType_t {
    char aiData[UPPER_AI_DATA_BUF_SIZE];        /**< AI数据 */
    size_t len;                                 /**< 数据长度 */
} UpperAiDataType_t;



class CommDeviceUpper : public CommDevice {
public:
    /**
     * @brief 构造函数
     */
    CommDeviceUpper();

    /**
     * @brief 析构函数
     */
    ~CommDeviceUpper();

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

    /**
     * @brief 写入协议DMA数据
     * @param [in] data: 协议数据
     * @return 参考app_config.h错误码定义
     */
    int SetProtocolDataDma(UpperDataProtocolType_t &data);

    /**
     * @brief 写入协议AI切片数据
     * @param [in] data: 协议数据
     * @return 参考app_config.h错误码定义
     */
    int SetProtocolDataAiSlice(UpperDataProtocolType_t &data);

private:

    /**
     * @brief 上位机Mongoose轮询线程
     */
    void UpperMongoosePollThread(void);

    /**
     * @brief AI队列刷新线程
     */
    void UpperAiQueueFlushThread(void);

    /**
     * @brief DMA队列刷新线程
     */
    void UpperDmaQueueFlushThread(void);

    /**
     * @brief 上位机Mongoose命令端口事件处理函数
     * @param [in] c: 连接对象句柄
     * @param [in] ev: 事件类型
     * @param [in] ev_data: 事件相关数据
     * @param [in] fn_data: 用户指针
     */
    static void UpperCmdMgHandler(struct mg_connection *c, int ev, void *ev_data, void *fn_data);

    /**
     * @brief 上位机Mongoose AI切片数据端口事件处理函数
     * @param [in] c: 连接对象句柄
     * @param [in] ev: 事件类型
     * @param [in] ev_data: 事件相关数据
     * @param [in] fn_data: 用户指针
     */
    static void UpperAiMgHandler(struct mg_connection *c, int ev, void *ev_data, void *fn_data);

    /**
     * @brief 上位机Mongoose AI数据wakeup事件处理函数
     * @param [in] c: 连接对象句柄
     * @param [in] ev: 事件类型
     * @param [in] ev_data: 事件相关数据
     * @param [in] fn_data: 用户指针
     */
    static void UpperAiWakeupHandler(struct mg_connection *c, int ev, void *ev_data, void *fn_data);

    /**
     * @brief 上位机Mongoose DMA数据wakeup事件处理函数
     * @param [in] c: 连接对象句柄
     * @param [in] ev: 事件类型
     * @param [in] ev_data: 事件相关数据
     * @param [in] fn_data: 用户指针
     */
    static void UpperDmaWakeupHandler(struct mg_connection *c, int ev, void *ev_data, void *fn_data);


    /**
     * @brief 上位机Mongoose 命令数据wakeup事件处理函数
     * @param [in] c: 连接对象句柄
     * @param [in] ev: 事件类型
     * @param [in] ev_data: 事件相关数据
     * @param [in] fn_data: 用户指针
     */
    static void UpperCmdWakeupHandler(struct mg_connection *c, int ev, void *ev_data, void *fn_data);



    /**
     * @brief 上位机Mongoose 接口板原始数据端口事件处理函数
     * @param [in] c: 连接对象句柄
     * @param [in] ev: 事件类型
     * @param [in] ev_data: 事件相关数据
     * @param [in] fn_data: 用户指针
     */
    static void UpperInterfaceDataMgHandler(struct mg_connection *c, int ev, void *ev_data, void *fn_data);

    /**
     * @brief 上位机数据解析线程
     */
    void UpperDataParseThread(void);

    /**
     * @brief 缓冲区中寻找一包完整数据
     * @param [out] frameOut: 完整帧数据
     * @return bool
     * @retval true: 存在完整数据
     * @retval false: 不存在完整数据
     */
    bool FindOnePacketData(std::vector<uint8_t> &frameOut);

private:
    UpperDeviceType_t device_;              /**< 上位机设备结构体 */

    std::thread *UpperMongoosePoll_;        /**< 上位机Mongoose轮询线程句柄 */
    std::atomic<bool> UpperMongoosePollQuite_; /**< 上位机Mongoose轮询线程退出标志 */

    std::thread *UpperDataParse_;           /**< 上位机数据解析线程句柄 */
    std::atomic<bool> UpperDataParseQuite_; /**< 上位机数据解析线程退出标志 */    

    std::thread *UpperAiFlushThread_;       /**< AI队列刷新线程句柄 */
    std::atomic<bool> UpperAiFlushQuite_;   /**< AI队列刷新线程退出标志 */

    std::thread *UpperDmaFlushThread_;      /**< DMA队列刷新线程句柄 */
    std::atomic<bool> UpperDmaFlushQuite_;  /**< DMA队列刷新线程退出标志 */

    std::unique_ptr<BlockQueue<UpperDataType_t>>    rawDataQueue_;   /**< 原始数据队列 */
    std::unique_ptr<std::vector<char>>              rawDataParseVector_;    /**< 原始数据解析向量 */

    std::unique_ptr<BlockQueue<std::vector<uint8_t>>>  dmaSendQueue_;  /**< DMA发送队列 */
    std::unique_ptr<BlockQueue<UpperAiDataType_t>>     aiSendQueue_;   /**< AI切片数据发送队列 */
    std::unique_ptr<BlockQueue<std::vector<uint8_t>>>  cmdSendQueue_;   /**< 命令数据发送队列 */
};


#endif
