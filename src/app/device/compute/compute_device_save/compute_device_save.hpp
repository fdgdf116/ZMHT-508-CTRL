/**
 * @file    compute_device_save.hpp
 * @brief   存储板设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#ifndef COMPUTE_DEVICE_SAVE_HPP_
#define COMPUTE_DEVICE_SAVE_HPP_

#include "compute_device.hpp"

#include <thread>
#include <map>
#include <functional>

#include "app_config.h"
#include "mongoose.h"
#include "block_queue.hpp"

#define COMPUTE_DEVICE_SAVE_DEBUG_EN               (0)     /**< 存储板调试打印开关 */

#define SAVE_RAW_DATA_BUF_SIZE                     (1024)  /**< 原始数据buf大小 */
#define SAVE_RAW_DATA_QUEUE_SIZE                   (10)    /**< 原始数据队列深度 */

#define SAVE_PRO_DATA_QUEUE_SIZE                   (10)    /**< 存储板协议数据投递队列深度 */ 


#define SAVE_INTERNAL_CMD_HEAD                     (0x03CCF0FF)    /**< 存储板命令帧头 */

#define SAVE_RECORD_FILE_PATH                       "/run/media/mmcblk0p3/"


typedef std::function<void(UpperDataProtocolType_t &, void*)> SaveCallback;  /**< 存储板命令处理回调函数 */

/**
 * @brief 存储板设备结构体
 * @note 存放存储板Net相关参数
 */
typedef struct SaveDeviceType_t {
    struct mg_mgr mgr;                      /**< Mongoose 句柄 */
    struct mg_connection *connect;          /**< Mongoose 连接句柄 */
    struct mg_connection *peerConnect;      /**< Mongoose 对端连接句柄 */
    std::string ip;                         /**< 设备IP */
    std::string port;                       /**< 设备Port */
    ConnStateType_e connState;              /**< 连接状态 */
}SaveDeviceType_t; 

/**
 * @brief 存储板数据包结构体
 */
typedef struct SaveDataType_t {
   char rawData[SAVE_RAW_DATA_BUF_SIZE];      /**< 原始数据 */
   size_t len;                                /**< 数据长度 */
}SaveDataType_t;


/**
 * @brief 存储板请求结构体
 */
typedef struct SaveRequestType_t {//
	int cmd_code;                   /**< 命令同步字 */
	int length;                     /**< 命令数据长度 */
	unsigned short count;           /**< 命令计数器 */
	unsigned short index;           /**< 命令类型 */
	unsigned int crc;               /**< 校验和 */ 
	unsigned short ori_index;       /**< ? */
	unsigned short des_index;       /**< ? */
}SaveRequestType_t;


class ComputeDeviceSave : public ComputeDevice {
public:
    /**
     * @brief 构造函数
     */
    ComputeDeviceSave();

    /**
     * @brief 析构函数
     */
    ~ComputeDeviceSave();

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
     * @brief 存储板Mongoose轮询线程
     */
    void SaveMongoosePollThread(void);

    /**
     * @brief 存储板Mongoose事件处理函数
     * @param [in] c: 连接对象句柄
     * @param [in] ev: 事件类型
     * @param [in] ev_data: 事件相关数据
     * @param [in] fn_data: 用户指针
     */
    static void SaveMgHandler(struct mg_connection *c, int ev, void *ev_data, void *fn_data);


    /**
     * @brief 存储板数据解析线程
     */
    void SaveDataParseThread(void);

    /**
     * @brief 存储板投递数据处理线程
     */
    void SaveSubmitProcThread(void);

    /**
     * @brief 开始记录
     * @param [in] data: 协议数据
     */
    static void SaveRecordStart(UpperDataProtocolType_t &data, void *userData);

    /**
     * @brief 停止记录
     * @param [in] data: 协议数据
     */
    static void SaveRecordStop(UpperDataProtocolType_t &data, void *userData);

    /**
     * @brief 删除文件
     * @param [in] data: 协议数据
     */
    static void SaveDeleteFile(UpperDataProtocolType_t &data, void *userData);

    /**
     * @brief 获取文件列表
     * @param [in] data: 协议数据
     */
    static void SaveGetFileList(UpperDataProtocolType_t &data, void *userData);

    /**
     * @brief AI板记录控制
     * @param [in] data: 协议数据
     */
    static void SaveAiRecordCtrl(UpperDataProtocolType_t &data, void *userData);


    /**
     * @brief 获取XML路径下所有寄存器
     * @note 参考陈佳豪输出存储板代码
     * @param [in] base_path: XML路径字符串
     * @param [out] msg_data: 存储获取到的寄存器信息
     * @return int > 0 成功， < 0 失败
     */
    int GetRegistersInPath(const std::string& base_path, char * msg_data);


private:
    SaveDeviceType_t device_;               /**< 存储板设备结构体 */

    std::thread *SaveMongoosePoll_;         /**< 存储板Mongoose轮询线程句柄 */
    bool SaveMongoosePollQuite_;            /**< 存储板Mongoose轮询线程退出标志 */

    std::thread *SaveDataParse_;            /**< 存储板数据解析线程句柄 */
    bool SaveDataParseQuite_;               /**< 存储板数据解析线程退出标志 */   

    std::thread *SaveSubmitProc_;           /**< 存储板投递数据处理线程句柄 */
    bool SaveSubmitProcQuite_;              /**< 存储板投递数据处理线程退出标志 */   

    std::unique_ptr<BlockQueue<SaveDataType_t>>       rawDataQueue_;   /**< 原始数据队列 */
    std::unique_ptr<BlockQueue<UpperDataProtocolType_t>>    dataQueue_;   /**< 协议数据投递队列 */


    std::map<SaveCtrlCMDIdType_e, SaveCallback> saveMap_; /**< 存储板回调函数表 */


};


#endif