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
#include <atomic>

#include "app_config.h"
#include "mongoose.h"
#include "block_queue.hpp"

#define COMPUTE_DEVICE_SAVE_DEBUG_EN               (0)     /**< 存储板调试打印开关 */

#define SAVE_RAW_DATA_BUF_SIZE                     (1024)  /**< 原始数据buf大小 */
#define SAVE_RAW_DATA_QUEUE_SIZE                   (10)    /**< 原始数据队列深度 */
#define SAVE_RAW_DATA_PARSE_VECTOR_SIZE            (1024)  /**< 原始数据解析向量深度 */
#define SAVE_CMD_DATA_QUEUE_SIZE                   (1024)  /**< 命令数据队列大小 */

#define SAVE_PRO_DATA_QUEUE_SIZE                   (10)    /**< 存储板协议数据投递队列深度 */ 

#define SAVE_DATA_MIN_LEN                          (16)    /**< 存储板数据最小长度 */


#define SAVE_INTERNAL_CMD_HEAD                     (0x03CCF0FF)    /**< 存储板命令帧头 */
#define SAVE_INTERNAL_RECV_HEAD                    (0x05CCF0FF)    /**< 存储板回复帧头 */

#define SAVE_TEMPERATURE_ABNORMAL_VALUE            (7000)  /**< 存储板温度异常阈值，单位0.01°C */
#define SAVE_TEMPERATURE_REQ_INTERVAL_MS           (5000)  /**< 存储板温度请求周期，单位ms */

#define SAVE_RECORD_FILE_PATH                       "/run/media/mmcblk0p3/"


typedef std::function<void(UpperDataProtocolType_t &, void*)> SaveCallback;  /**< 存储板命令处理回调函数 */

/**
 * @brief 存储板XML寄存器信息
 */
typedef struct SaveXmlRegInfoType_t {
    std::string name;                       /**< 寄存器名称 */
    uint64_t addr;                          /**< 寄存器地址 */
    uint32_t value;                         /**< 寄存器值 */
    uint32_t delay;                         /**< 配置延时 */
}SaveXmlRegInfoType_t;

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
    struct mg_connection *wakeupConn_;      /**< wakeup管道连接 */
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
}SaveRequestType_t;


/**
 * @brief 存储板回复协议数据
 */
typedef struct SaveRespondProtocolType_t {
    uint32_t head;                              /**< 帧头 */
    uint32_t len;                               /**< 数据长度, 除去帧头、长度、计数、命令ID、校验的长度 */
    uint16_t count;                             /**< 帧计数 */
    uint16_t cmdId;                             /**< 命令ID */
    uint32_t checkSum;                          /**< 校验和 */

    std::vector<uint8_t> fram;                     /**< 原始数据 */
}SaveRespondProtocolType_t;

/**
 * @brief 存储板内部协议命令ID枚举
 */
typedef enum SaveInternalCMDIdType_e {

    SAVE_INT_CMD_SET_SYSTEM_TIME = 0x0102,      /**< 设置系统时间 */

    SAVE_INT_CMD_WRITE_PLAN_OP  = 0x0200,       /**< 写盘操作 */

    SAVE_INT_CMD_DELETE_FILE_DIR = 0x0301,      /**< 删除文件或目录 */
    SAVE_INF_CMD_GET_FILE_LIST   = 0x0303,      /**< 获取文件列表 */

    SAVE_INT_CMD_WRITE_FPGA_REG = 0x0400,       /**< 写FPGA寄存器 */
    SAVE_INT_CMD_READ_FPGA_REG  = 0x0401,       /**< 读FPGA寄存器 */

    SAVE_INT_CMD_EMMC_CREATE_FILE_DIR = 0x0501,      /**< EMMC创建文件或目录 */
    SAVE_INT_CMD_EMMC_DELETE_FILE_DIR = 0x0502,      /**< EMMC删除文件或目录 */
    SAVE_INT_CMD_EMMC_RENAME_FILE_DIR = 0x0503,      /**< EMMC重命名文件或目录 */
    SAVE_INT_CMD_EMMC_GET_FILE_LIST   = 0x0504,      /**< EMMC获取文件列表 */

    SAVE_INT_CMD_AI_CTRL_START   = 0x0601,      /**< AI板控制开始传输 */
    SAVE_INT_CMD_AI_CTRL_STOP    = 0x0602,      /**< AI板控制停止传输 */

    SAVE_INT_CMD_GET_TELEMETRY   = 0x0700,      /**< 获取遥测数据*/
    SAVE_INT_CMD_GET_TEMPERATURE = 0x0701,      /**< 获取温度数据 */
}SaveInternalCMDIdType_e;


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
     * @brief 存储板Mongoose 命令数据wakeup事件处理函数
     * @param [in] c: 连接对象句柄
     * @param [in] ev: 事件类型
     * @param [in] ev_data: 事件相关数据
     * @param [in] fn_data: 用户指针
     */
    static void SaveCmdWakeupHandler(struct mg_connection *c, int ev, void *ev_data, void *fn_data);


    /**
     * @brief 存储板数据解析线程
     */
    void SaveDataParseThread(void);

    /**
     * @brief 缓冲区中寻找一包完整数据
     * @param [out] frameOut: 完整帧数据
     * @return bool
     * @retval true: 存在完整数据
     * @retval false: 不存在完整数据
     */
    bool FindOnePacketData(std::vector<uint8_t> &frameOut);


    /**
     * @brief 构建获取文件列表命令协议数据
     * @param [out] proData: 构建后的协议数据
     * @param [in] saveRespon: 解析后的存储板回复数据
     * @return 参考app_config.h错误码定义
     */
    int MakeGetFileListProtocolData(UpperDataProtocolType_t &proData, SaveRespondProtocolType_t &saveRespon);

    /**
     * @brief 构建AI控制命令协议数据
     * @param [out] proData: 构建后的协议数据
     * @param [in] saveRespon: 解析后的存储板回复数据
     * @return 参考app_config.h错误码定义
     */
    int MakeAiCtrlProtocolData(UpperDataProtocolType_t &proData, SaveRespondProtocolType_t &saveRespon);

    /**
     * @brief 构建遥测命令协议数据
     * @param [out] proData: 构建后的协议数据
     * @param [in] saveRespon: 解析后的存储板回复数据
     * @return 参考app_config.h错误码定义
     */
    int MakeSaveTelemetryProtocolData(UpperDataProtocolType_t &proData, SaveRespondProtocolType_t &saveRespon);


    /**
     * @brief 构建获取温度命令协议数据
     * @param [out] proData: 构建后的协议数据
     * @param [in] saveRespon: 解析后的存储板回复数据
     * @return 参考app_config.h错误码定义
     */
    int MakeSaveTemperatureProtocolData(UpperDataProtocolType_t &proData, SaveRespondProtocolType_t &saveRespon);


    /**
     * @brief 存储板投递数据处理线程
     */
    void SaveSubmitProcThread(void);

    /**
     * @brief 存储板温度请求线程
     */
    void SaveTemperatureRequestThread(void);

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
     * @brief 获取遥测
     * @param [in] data: 协议数据
     */
    static void SaveGetTelemetry(UpperDataProtocolType_t &data, void *userData);

    /**
     * @brief 同步系统时间
     * @param [in] data: 协议数据
     */
    static void SaveSyncSystemTime(UpperDataProtocolType_t &data, void *userData);


    /**
     * @brief 获取XML路径下所有寄存器
     * @note 参考陈佳豪输出存储板代码
     * @param [in] base_path: XML路径字符串
     * @param [out] info: 存储获取到的寄存器信息
     * @return int > 0 成功， < 0 失败
     */
    int GetRegistersInPath(const std::string& base_path, std::vector<SaveXmlRegInfoType_t> &info);


private:
    SaveDeviceType_t device_;               /**< 存储板设备结构体 */

    std::thread *SaveMongoosePoll_;         /**< 存储板Mongoose轮询线程句柄 */
    std::atomic<bool> SaveMongoosePollQuite_; /**< 存储板Mongoose轮询线程退出标志 */

    std::thread *SaveDataParse_;            /**< 存储板数据解析线程句柄 */
    std::atomic<bool> SaveDataParseQuite_;  /**< 存储板数据解析线程退出标志 */   

    std::thread *SaveSubmitProc_;           /**< 存储板投递数据处理线程句柄 */
    std::atomic<bool> SaveSubmitProcQuite_; /**< 存储板投递数据处理线程退出标志 */   

    std::thread *SaveTemperatureRequest_;   /**< 存储板温度请求线程句柄 */
    std::atomic<bool> SaveTemperatureRequestQuite_; /**< 存储板温度请求线程退出标志 */

    std::unique_ptr<BlockQueue<SaveDataType_t>>       rawDataQueue_;   /**< 原始数据队列 */
    std::unique_ptr<std::vector<char>>         rawDataParseVector_;    /**< 原始数据解析向量 */
    std::unique_ptr<BlockQueue<UpperDataProtocolType_t>>    dataQueue_;   /**< 协议数据投递队列 */
    std::unique_ptr<BlockQueue<std::vector<uint8_t>>>  cmdSendQueue_;   /**< 命令数据发送队列 */


    std::map<SaveCtrlCMDIdType_e, SaveCallback> saveMap_; /**< 存储板回调函数表 */


};


#endif