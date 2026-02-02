/**
 * @file    work_manager.cpp
 * @brief   工作管理模块
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */


#include <functional>

#include "work_manager.hpp"

#include "thread.hpp"

/**
 * @brief 构造函数
 */
WorkManager::WorkManager() : workManagerRecv_(nullptr),
                         workManagerRecvQuite_(true)   
{

    recvDataQueue_ = std::make_unique<BlockQueue<UpperDataProtocolType_t>>(RECV_DATA_QUEUE_SIZE);
    if (!recvDataQueue_) {
        FWLOG_ERROR("recvDataQueue_ make failed!");
    }



}


/**
 * @brief 析构函数
 */
WorkManager::~WorkManager()
{

}

/**
 * @brief 启动工作管理服务
 * @return int
 * @retval 参考app_config.h中错误码定义
 */
int WorkManager::ServerStart(DeviceSharedPtrParamType_t param)
{
    int ret = FW_SUCCESS;

    do {

        deviceHandle_ = param;

        /* 创建工作管理接收线程 */
        workManagerRecv_ = new std::thread(std::bind(&WorkManager::WorkManagerRecvThread, this));
        if (!workManagerRecv_) {
            FWLOG_ERROR("Thread workManagerRecv_ create failed!");
            ret = FW_ERROR;
            break;
        } else {
            workManagerRecvQuite_ = false;
        }


    } while (0);

    return ret;
}


/**
 * @brief 停止工作管理服务
 * @return int
 * @retval 参考app_config.h中错误码定义
 */
int WorkManager::ServerStop()
{
    workManagerRecvQuite_ = true;
    DestoryThread(workManagerRecv_);
    return FW_SUCCESS;
}


/**
 * @brief 获取协议解析数据
 * @param [out] data: 解析后的数据
 * @param [in] time_out: 超时时间
 * @return 参考app_config.h错误码定义
 */
int WorkManager::GetProtocolData(UpperDataProtocolType_t &data, int time_out)
{
    return (recvDataQueue_->wait_for(data, time_out)) ? FW_SUCCESS : FW_ERROR;
}

/**
 * @brief 设置协议解析数据
 * @param [in] data: 解析后的数据
 * @return 参考app_config.h错误码定义
 */
int WorkManager::SetProtocolData(UpperDataProtocolType_t &data)
{
    if (recvDataQueue_->full()) {
        UpperDataProtocolType_t tempData = {};
        recvDataQueue_->wait(tempData);
        FWLOG_WARN("Work manager set protocol data overflow!");
    }
    recvDataQueue_->push_back(data);
    return FW_SUCCESS;
}


/**
 * @brief 工作管理接收线程
 */
void WorkManager::WorkManagerRecvThread(void)
{

    UpperDataProtocolType_t tmpData = {0};
    int ret = FW_SUCCESS;

    if (!deviceHandle_.UpperPtr) {
        FWLOG_ERROR("Upper device ptr is null, please check Upper open!");
        workManagerRecvQuite_ = true;
    }

    if (!deviceHandle_.AiPtr) {
        FWLOG_ERROR("Ai device ptr is null, please check Ai open!");
        workManagerRecvQuite_ = true;
    }

    if (!deviceHandle_.CtrlPtr) {
        FWLOG_ERROR("Ctrl device ptr is null, please check Ctrl open!");
        workManagerRecvQuite_ = true;
    }

    if (!deviceHandle_.InterfacePtr1) {
        FWLOG_ERROR("Interface1 device ptr is null, please check Interface1 open!");
        workManagerRecvQuite_ = true;
    }

    if (!deviceHandle_.InterfacePtr2) {
        FWLOG_ERROR("Interface2 device ptr is null, please check Interface2 open!");
        workManagerRecvQuite_ = true;
    }

    if (!deviceHandle_.InterfacePtr3) {
        FWLOG_ERROR("Interface3 device ptr is null, please check Interface3 open!");
        workManagerRecvQuite_ = true;
    }

    if (!deviceHandle_.SavePtr) {
        FWLOG_ERROR("Save device ptr is null, please check Save open!");
        workManagerRecvQuite_ = true;
    }


    auto upperDevice = std::dynamic_pointer_cast<CommDeviceUpper>(deviceHandle_.UpperPtr);
    auto aiDevice = std::dynamic_pointer_cast<ComputeDeviceAI>(deviceHandle_.AiPtr);
    auto ctrlDevice = std::dynamic_pointer_cast<ComputeDeviceCtrl>(deviceHandle_.CtrlPtr);
    auto interface1Device = std::dynamic_pointer_cast<ComputeDeviceInterface>(deviceHandle_.InterfacePtr1);
    auto interface2Device = std::dynamic_pointer_cast<ComputeDeviceInterface>(deviceHandle_.InterfacePtr2);
    auto interface3Device = std::dynamic_pointer_cast<ComputeDeviceInterface>(deviceHandle_.InterfacePtr3);
    auto saveDevice = std::dynamic_pointer_cast<ComputeDeviceSave>(deviceHandle_.SavePtr);


    while (!workManagerRecvQuite_)
    {
        ret = this->GetProtocolData(tmpData, 100);
        if (ret != FW_SUCCESS) {
            continue;
        }

        switch (tmpData.devId) {

            /* 调用对应设备的转发接口 */
            case DeviceIdType_e::DEVICE_ID_MASTER_CTRL: {
                ret = ctrlDevice->SetProtocolData(tmpData);
                if (ret != FW_SUCCESS) {
                    FWLOG_WARN("Msater ctrl set protocol data failed!");
                }
                break;
            }

            case DeviceIdType_e::DEVICE_ID_SAVE_BOARD: {
                ret = saveDevice->SetProtocolData(tmpData);
                if (ret != FW_SUCCESS) {
                    FWLOG_WARN("Save set protocol data failed!");
                }
                break;
            }

            case DeviceIdType_e::DEVICE_ID_IF1_BOARD: {
                ret = interface1Device->SetProtocolData(tmpData);
                if (ret != FW_SUCCESS) {
                    FWLOG_WARN("Interface set protocol data failed!");
                }
                break;
            }

            case DeviceIdType_e::DEVICE_ID_IF2_BOARD: {
                ret = interface2Device->SetProtocolData(tmpData);
                if (ret != FW_SUCCESS) {
                    FWLOG_WARN("Interface set protocol data failed!");
                }
                break;
            }
            
            case DeviceIdType_e::DEVICE_ID_IF3_BOARD: {
                ret = interface3Device->SetProtocolData(tmpData);
                if (ret != FW_SUCCESS) {
                    FWLOG_WARN("Interface set protocol data failed!");
                }
                break;
            }

            case DeviceIdType_e::DEVICE_ID_AI_BOARD: {
                ret = aiDevice->SetProtocolData(tmpData);
                if (ret != FW_SUCCESS) {
                    FWLOG_WARN("AI set protocol data failed!");
                }

                break;
            }

            case DeviceIdType_e::DEVICE_ID_UPPER: {
                ret = upperDevice->SetProtocolData(tmpData);
                if (ret != FW_SUCCESS) {
                    FWLOG_WARN("Upper set protocol data failed!");
                }

                break;
            }

            case DeviceIdType_e::DEVICE_ID_UPPER_DMA_DATA: {
                ret = upperDevice->SetProtocolDataDma(tmpData);
                if (ret != FW_SUCCESS) {
                    FWLOG_WARN("Upper set protocol dma data failed!");
                }

                break;
            }

            case DeviceIdType_e::DEVICE_ID_UPPER_AI_DATA: {
                ret = upperDevice->SetProtocolDataAiSlice(tmpData);
                if (ret != FW_SUCCESS) {
                    FWLOG_WARN("Upper set protocol ai slice data failed!");
                }

                break;
            }

        }


    }

}


IMPLEMENT_SINGLETON(WorkManager)