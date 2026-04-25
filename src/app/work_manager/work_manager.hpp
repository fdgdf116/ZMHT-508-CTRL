/**
 * @file    work_manager.hpp
 * @brief   工作管理模块
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#ifndef WORK_MANAGER_HPP_
#define WORK_MANAGER_HPP_

#include <thread>
#include <atomic>

#include "app_config.h"
#include "u_single.h"

#include "comm_device_upper.hpp"
#include "compute_device_ai.hpp"
#include "compute_device_ctrl.hpp"
#include "compute_device_interface.hpp"
#include "compute_device_save.hpp"

#define RECV_DATA_QUEUE_SIZE                 (100 * 1024)    /**< 接收数据队列深度 */

/**
 * @brief 设备指针参数结构体
 */
typedef struct DeviceSharedPtrParamType_t {
    DeviceSharedPtr UpperPtr;               /**< 上位机设备指针 */
    DeviceSharedPtr AiPtr;                  /**< AI板设备指针 */
    DeviceSharedPtr CtrlPtr;                /**< 主控板设备指针 */
    DeviceSharedPtr InterfacePtr1;          /**< 接口板1设备指针 */
    DeviceSharedPtr InterfacePtr2;          /**< 接口板2设备指针 */
    DeviceSharedPtr InterfacePtr3;          /**< 接口板3设备指针 */
    DeviceSharedPtr SavePtr;                /**< 存储板设备指针 */
}DeviceSharedPtrParamType_t;

/**
 * @brief 工作管理通道枚举
 */
typedef enum WorkManagerChannelType_e {
    WORK_MANAGER_TYPE_CMD = 0,              /**< 命令通道 */
    WORK_MANAGER_TYPE_DATA = 1,             /**< 数据通道 */
}WorkManagerChannelType_e;

/**
 * @brief 命令回复错误码
 */
typedef enum CMDResponseErrCodeType_e {
    CMD_RESPONSE_SUCCESS = 0,                       /**< 成功 */
    CMD_RESPONSE_UNKNOW_ERROR,                      /**< 未知错误 */
    CMD_RESPONSE_INVALID_CMD,                       /**< 无效命令 */
    CMD_RESPONSE_AI_BOARD_NOT_CONNECTED,            /**< AI板未连接 */
    CMD_RESPONSE_SAVE_BOARD_NOT_CONNECTED,          /**< 存储板未连接 */
    CMD_RESPONSE_INTERFACE_BOARD_NOT_CONNECTED,     /**< 接口板未连接 */
    CMD_RESPONSE_CAMERA_COMM_ERROR,                 /**< 相机通信异常 */
    CMD_RESPONSE_INTERFACE_BOARD_REPEAT_UP,         /**< 接口板重复上电 */
    CMD_RESPONSE_INTERFACE_BOARD_RESET_ERROR,       /**< 接口板复位失败 */
    CMD_RESPONSE_INTERFACE_BOARD_KB_TRAN_ERROR,     /**< 接口板KB文件传输失败 */
    CMD_RESPONSE_MASTER_COMPRESS_DOWN_REPEAT_START, /**< 主控板压缩下传重复启动 */
    CMD_RESPONSE_CAMERA_CONFIG_VISIT_FAILED,        /**< 相机配置文件访问失败 */
    CMD_RESPONSE_CAMERA_TRIGGER_DIFFERENT,          /**< 相机触发模式不一致 */
    CMD_RESPONSE_EXT_TRIGGER_HAS_INTERNAL,          /**< 相机外触发启动失败,相机存在内触发模式 */


    /* Max Value 255 */
} CMDResponseErrCodeType_e;

class WorkManager
{
public:

    /**
     * @brief 构造函数
     */
    WorkManager();

    /**
     * @brief 析构函数
     */
    ~WorkManager();


    /**
     * @brief 启动工作管理服务
     * @return int
     * @retval 参考app_config.h中错误码定义
     */
    int ServerStart(DeviceSharedPtrParamType_t param);


    /**
     * @brief 停止工作管理服务
     * @return int
     * @retval 参考app_config.h中错误码定义
     */
    int ServerStop();


    /**
     * @brief 获取协议解析数据
     * @param [out] data: 解析后的数据
     * @param [in] time_out: 超时时间
     * @param [in] channel: 通道类型
     * @return 参考app_config.h错误码定义
     */
    int GetProtocolData(UpperDataProtocolType_t &data, int time_out, WorkManagerChannelType_e channel);


    /**
     * @brief 设置协议解析数据
     * @param [in] data: 解析后的数据
     * @param [in] channel: 通道类型
     * @return 参考app_config.h错误码定义
     */
    int SetProtocolData(UpperDataProtocolType_t &data, WorkManagerChannelType_e channel);

    /**
     * @brief 命令响应处理
     * @param [in] req: 请求协议数据
     * @param [in] resault: 响应结果
     */
    void ProcessCMDResponse(UpperDataProtocolType_t &req, CMDResponseErrCodeType_e resault);

private:

    /**
     * @brief 工作管理命令接收线程
     */
    void WorkManagerCMDRecvThread(void);

    /**
     * @brief 工作管理数据接收线程
     */
    void WorkManagerDATARecvThread(void);


private:

    std::thread *workManagerCMDRecv_;  /**< 工作管理命令接收线程句柄 */
    std::atomic<bool> workManagerCMDRecvQuite_; /**< 工作管理命令接收线程退出标志 */ 

    std::thread *workManagerDATARecv_; /**< 工作管理数据接收线程句柄 */
    std::atomic<bool> workManagerDATARecvQuite_; /**< 工作管理数据接收线程退出标志 */ 


    DeviceSharedPtrParamType_t deviceHandle_;   /**< 设备句柄 */

    std::unique_ptr<BlockQueue<UpperDataProtocolType_t>>    recvCMDDataQueue_;    /**< 接收命令数据队列 */
    std::unique_ptr<BlockQueue<UpperDataProtocolType_t>>    recvDATADataQueue_;   /**< 接收数据数据队列 */


    DECLARE_SINGLETON(WorkManager)
};




#endif
