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


#include "comm_device.hpp"

#include "app_config.h"
#include "mongoose.h"
#include "block_queue.hpp"

#define COMM_DEVICE_UPPER_DEBUG_EN                  (0)     /**< 上位机调试打印开关 */

#define UPPER_RAW_DATA_BUF_SIZE                     (1024)  /**< 原始数据buf大小 */
#define UPPER_RAW_DATA_QUEUE_SIZE                   (10)    /**< 原始数据队列深度 */
#define UPPER_RAW_DATA_PARSE_VECTOR_SIZE            (1024)  /**< 原始数据解析向量深度 */
#define UPPER_PARSE_DATA_QUEUE_SIZE                 (10)    /**< 解析后数据队列深度 */

#define UPPER_DATA_MIN_LEN                          (10)    /**< 上位机数据最小长度 */

/**
 * @brief 上位机设备结构体
 * @note 存放上位机Net相关参数
 */
typedef struct UpperDeviceType_t {
    struct mg_mgr mgr;                      /**< Mongoose 句柄 */
    struct mg_connection *connect;          /**< Mongoose 连接句柄 */
    std::string ip;                         /**< 设备IP */
    std::string port;                       /**< 设备Port */
}UpperDeviceType_t; 

/**
 * @brief 上位机数据包结构体
 */
typedef struct UpperDataType_t {
   char rawData[UPPER_RAW_DATA_BUF_SIZE];   /**< 原始数据 */
   size_t len;                              /**< 数据长度 */
}UpperDataType_t;

/**
 * @brief 上位机数据协议结构体
 */
typedef struct UpperDataProtocolType_t {
    uint16_t    head;               /**< 协议头 */
    uint16_t    count;              /**< 帧计数 */
    uint8_t     len;                /**< 数据长度 */
    uint8_t     devId;              /**< 设备ID */
    uint16_t    cmdId;              /**< 指令ID */     
    uint8_t     checkSum;           /**< 校验 */

    std::vector<uint8_t> frame;     /**< 完整原始数据 */
}UpperDataProtocolType_t;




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
     * @brief 获取协议解析数据
     * @param [out] data: 解析后的数据
     * @param [in] time_out: 超时时间
     * @return 参考app_config.h错误码定义
     */
    int GetProtocolData(UpperDataProtocolType_t &data, int time_out);

private:

    /**
     * @brief 上位机Mongoose轮询线程
     */
    void UpperMongoosePollThread(void);

    /**
     * @brief 上位机Mongoose事件处理函数
     * @param [in] c: 连接对象句柄
     * @param [in] ev: 事件类型
     * @param [in] ev_data: 事件相关数据
     * @param [in] fn_data: 用户指针
     */
    static void UpperMgHandler(struct mg_connection *c, int ev, void *ev_data, void *fn_data);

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
    bool UpperMongoosePollQuite_;           /**< 上位机Mongoose轮询线程退出标志 */

    std::thread *UpperDataParse_;           /**< 上位机数据解析线程句柄 */
    bool UpperDataParseQuite_;              /**< 上位机数据解析线程退出标志 */    

    std::unique_ptr<BlockQueue<UpperDataType_t>>    rawDataQueue_;   /**< 原始数据队列 */
    std::unique_ptr<std::vector<char>>              rawDataParseVector_;    /**< 原始数据解析向量 */
    std::unique_ptr<BlockQueue<UpperDataProtocolType_t>>    parseDataQueue_;    /**< 解析后数据队列 */
};


#endif