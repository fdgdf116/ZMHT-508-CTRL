/**
 * @file    work_manager.hpp
 * @brief   工作管理模块
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#ifndef WORK_MANAGER_HPP_
#define WORK_MANAGER_HPP_

#include <thread>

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
     * @return 参考app_config.h错误码定义
     */
    int GetProtocolData(UpperDataProtocolType_t &data, int time_out);


    /**
     * @brief 设置协议解析数据
     * @param [in] data: 解析后的数据
     * @return 参考app_config.h错误码定义
     */
    int SetProtocolData(UpperDataProtocolType_t &data);

private:

    /**
     * @brief 工作管理接收线程
     */
    void WorkManagerRecvThread(void);


private:

    std::thread *workManagerRecv_;  /**< 工作管理接收线程句柄 */
    bool workManagerRecvQuite_;     /**< 工作管理接收线程退出标志 */ 


    DeviceSharedPtrParamType_t deviceHandle_;   /**< 设备句柄 */

    std::unique_ptr<BlockQueue<UpperDataProtocolType_t>>    recvDataQueue_;    /**< 接收数据队列 */


    DECLARE_SINGLETON(WorkManager)
};




#endif
