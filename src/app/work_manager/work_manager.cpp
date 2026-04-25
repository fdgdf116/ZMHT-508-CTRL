/**
 * @file    work_manager.cpp
 * @brief   工作管理模块
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */


#include <functional>

#include "work_manager.hpp"

#include "thread.hpp"
#include "util.h"

/**
 * @brief 构造函数
 */
WorkManager::WorkManager() : workManagerCMDRecv_(nullptr),
                        workManagerCMDRecvQuite_(true),
                        workManagerDATARecv_(nullptr),
                        workManagerDATARecvQuite_(true)
{

    recvCMDDataQueue_ = std::make_unique<BlockQueue<UpperDataProtocolType_t>>(RECV_DATA_QUEUE_SIZE);
    if (!recvCMDDataQueue_) {
        FWLOG_ERROR("recvCMDDataQueue_ make failed!");
    }

    recvDATADataQueue_ = std::make_unique<BlockQueue<UpperDataProtocolType_t>>(RECV_DATA_QUEUE_SIZE);
    if (!recvDATADataQueue_) {
        FWLOG_ERROR("recvDATADataQueue_ make failed!");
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
        workManagerCMDRecv_ = new std::thread(std::bind(&WorkManager::WorkManagerCMDRecvThread, this));
        if (!workManagerCMDRecv_) {
            FWLOG_ERROR("Thread workManagerCMDRecv_ create failed!");
            ret = FW_ERROR;
            break;
        } else {
            workManagerCMDRecvQuite_ = false;
        }

        /* 创建工作管理接收线程 */
        workManagerDATARecv_ = new std::thread(std::bind(&WorkManager::WorkManagerDATARecvThread, this));
        if (!workManagerDATARecv_) {
            FWLOG_ERROR("Thread workManagerDATARecv_ create failed!");
            ret = FW_ERROR;
            break;
        } else {
            workManagerDATARecvQuite_ = false;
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
    workManagerCMDRecvQuite_ = true;
    workManagerDATARecvQuite_ = true;
    DestoryThread(workManagerCMDRecv_);
    DestoryThread(workManagerDATARecv_);
    return FW_SUCCESS;
}


/**
 * @brief 获取协议解析数据
 * @param [out] data: 解析后的数据
 * @param [in] time_out: 超时时间
 * @param [in] channel: 通道类型
 * @return 参考app_config.h错误码定义
 */
int WorkManager::GetProtocolData(UpperDataProtocolType_t &data, int time_out, WorkManagerChannelType_e channel)
{
    switch (channel) {
        case WORK_MANAGER_TYPE_CMD:     { return (recvCMDDataQueue_->wait_for (data, time_out)) ? FW_SUCCESS : FW_ERROR; }
        case WORK_MANAGER_TYPE_DATA:    { return (recvDATADataQueue_->wait_for(data, time_out)) ? FW_SUCCESS : FW_ERROR; }
        default:                        { FWLOG_ERROR("Invalid channel param:%d", channel); return FW_ERROR;             }
    }
}

/**
 * @brief 设置协议解析数据
 * @param [in] data: 解析后的数据
 * @param [in] channel: 通道类型
 * @return 参考app_config.h错误码定义
 */
int WorkManager::SetProtocolData(UpperDataProtocolType_t &data, WorkManagerChannelType_e channel)
{
    int ret = FW_SUCCESS;

    UpperDataProtocolType_t tempData = {};

    switch (channel) {
        case WORK_MANAGER_TYPE_CMD: 
        {
            if (recvCMDDataQueue_->full()) {
                recvCMDDataQueue_->wait(tempData);
                FWLOG_WARN("Work manager cmd set protocol data overflow!");
            }
            recvCMDDataQueue_->push_back(data);
            break;
        }
        case WORK_MANAGER_TYPE_DATA: 
        {
            if (recvDATADataQueue_->full()) {
                recvDATADataQueue_->wait(tempData);
                FWLOG_WARN("Work manager data set protocol data overflow!");
            }
            recvDATADataQueue_->push_back(data);
            break;
        }
        default: 
        {
            ret = FW_ERROR;
            break;
        }
    }

    return ret;
}




/**
 * @brief 命令响应处理
 * @param [in] req: 请求协议数据
 * @param [in] resault: 响应结果
 */
void WorkManager::ProcessCMDResponse(UpperDataProtocolType_t &req, CMDResponseErrCodeType_e resault)
{
    unsigned char responseBuf[256] = {0};
    UpperDataProtocolType_t responseProData = {0};
    int pos = 0;
    static uint16_t countNum = 0;
    /**
     * @note 返回结果数据总长10字节,去除头2个字节,因此len长度应该是8
     */
    const uint8_t cmdLen = 8;

    uint8_t crc = 0;
    int crcOffset = 0;
    uint16_t tmp = 0;
    uint8_t resaultPayload = (uint8_t)resault;

    const uint16_t frameHead = ntohs(UPPER_NET_CMD_HEAD_RES);

    do {
        
        memset(responseBuf, 0x0, sizeof(responseBuf));

        memcpy(responseBuf + pos, &frameHead, sizeof(uint16_t));
        pos += sizeof(uint16_t);

        crcOffset = pos;

        tmp = ntohs(countNum);
        memcpy(responseBuf + pos, &tmp, sizeof(uint16_t));
        pos += sizeof(uint16_t);

        memcpy(responseBuf + pos, &cmdLen, sizeof(uint8_t));
        pos += sizeof(uint8_t);
        memcpy(responseBuf + pos, &req.devId, sizeof(uint8_t));
        pos += sizeof(uint8_t);

        tmp = ntohs(req.cmdId);
        memcpy(responseBuf + pos, &tmp, sizeof(uint16_t));
        pos += sizeof(uint16_t);
        memcpy(responseBuf + pos, &resaultPayload, sizeof(uint8_t));
        pos += sizeof(uint8_t);

        crc = sum_crc(responseBuf + crcOffset, pos - crcOffset);
        memcpy(responseBuf + pos, &crc, sizeof(uint8_t));
        pos += sizeof(uint8_t);

        countNum ++;

        responseProData.frame.clear();
        responseProData.frame.insert(responseProData.frame.end(), responseBuf, responseBuf + pos);

        responseProData.devId = DEVICE_ID_UPPER;

        /* 数据发送到 WorkManager */
        WorkManager::GetInstance()->SetProtocolData(responseProData, WORK_MANAGER_TYPE_CMD);
    } while (0);
}


/**
 * @brief 工作管理命令接收线程
 */
void WorkManager::WorkManagerCMDRecvThread(void)
{

    UpperDataProtocolType_t tmpData = {0};
    int ret = FW_SUCCESS;

    if (!deviceHandle_.UpperPtr) {
        FWLOG_ERROR("Upper device ptr is null, please check Upper open!");
        workManagerCMDRecvQuite_ = true;
    }

    if (!deviceHandle_.AiPtr) {
        FWLOG_ERROR("Ai device ptr is null, please check Ai open!");
        workManagerCMDRecvQuite_ = true;
    }

    if (!deviceHandle_.CtrlPtr) {
        FWLOG_ERROR("Ctrl device ptr is null, please check Ctrl open!");
        workManagerCMDRecvQuite_ = true;
    }

    if (!deviceHandle_.InterfacePtr1) {
        FWLOG_ERROR("Interface1 device ptr is null, please check Interface1 open!");
        workManagerCMDRecvQuite_ = true;
    }

    if (!deviceHandle_.InterfacePtr2) {
        FWLOG_ERROR("Interface2 device ptr is null, please check Interface2 open!");
        workManagerCMDRecvQuite_ = true;
    }

    if (!deviceHandle_.InterfacePtr3) {
        FWLOG_ERROR("Interface3 device ptr is null, please check Interface3 open!");
        workManagerCMDRecvQuite_ = true;
    }

    if (!deviceHandle_.SavePtr) {
        FWLOG_ERROR("Save device ptr is null, please check Save open!");
        workManagerCMDRecvQuite_ = true;
    }


    auto upperDevice = std::dynamic_pointer_cast<CommDeviceUpper>(deviceHandle_.UpperPtr);
    auto aiDevice = std::dynamic_pointer_cast<ComputeDeviceAI>(deviceHandle_.AiPtr);
    auto ctrlDevice = std::dynamic_pointer_cast<ComputeDeviceCtrl>(deviceHandle_.CtrlPtr);
    auto interface1Device = std::dynamic_pointer_cast<ComputeDeviceInterface>(deviceHandle_.InterfacePtr1);
    auto interface2Device = std::dynamic_pointer_cast<ComputeDeviceInterface>(deviceHandle_.InterfacePtr2);
    auto interface3Device = std::dynamic_pointer_cast<ComputeDeviceInterface>(deviceHandle_.InterfacePtr3);
    auto saveDevice = std::dynamic_pointer_cast<ComputeDeviceSave>(deviceHandle_.SavePtr);


    while (!workManagerCMDRecvQuite_)
    {
        ret = this->GetProtocolData(tmpData, 100, WORK_MANAGER_TYPE_CMD);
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

            case DeviceIdType_e::DEVICE_ID_UPPER_CTRL_DMA_CLEAR: {
                ret = upperDevice->Ctrl(CommDevice::COMM_DEVICE_CMD_CLEAR_DMA_SEND_QUE, nullptr, 0); 
                if (ret != FW_SUCCESS) {
                    FWLOG_WARN("Upper set %02x ctrl failed!", DEVICE_ID_UPPER_CTRL_DMA_CLEAR);
                }

                break;
            }
        }
    }
}


/**
 * @brief 工作管理数据接收线程
 */
void WorkManager::WorkManagerDATARecvThread(void)
{
    
    UpperDataProtocolType_t tmpData = {0};
    int ret = FW_SUCCESS;

    if (!deviceHandle_.UpperPtr) {
        FWLOG_ERROR("Upper device ptr is null, please check Upper open!");
        workManagerDATARecvQuite_ = true;
    }

    if (!deviceHandle_.CtrlPtr) {
        FWLOG_ERROR("Ctrl device ptr is null, please check Ctrl open!");
        workManagerCMDRecvQuite_ = true;
    }

    if (!deviceHandle_.InterfacePtr1) {
        FWLOG_ERROR("Interface1 device ptr is null, please check Interface1 open!");
        workManagerDATARecvQuite_ = true;
    }

    if (!deviceHandle_.InterfacePtr2) {
        FWLOG_ERROR("Interface2 device ptr is null, please check Interface2 open!");
        workManagerDATARecvQuite_ = true;
    }

    if (!deviceHandle_.InterfacePtr3) {
        FWLOG_ERROR("Interface3 device ptr is null, please check Interface3 open!");
        workManagerDATARecvQuite_ = true;
    }


    auto upperDevice = std::dynamic_pointer_cast<CommDeviceUpper>(deviceHandle_.UpperPtr);
    auto ctrlDevice = std::dynamic_pointer_cast<ComputeDeviceCtrl>(deviceHandle_.CtrlPtr);
    auto interface1Device = std::dynamic_pointer_cast<ComputeDeviceInterface>(deviceHandle_.InterfacePtr1);
    auto interface2Device = std::dynamic_pointer_cast<ComputeDeviceInterface>(deviceHandle_.InterfacePtr2);
    auto interface3Device = std::dynamic_pointer_cast<ComputeDeviceInterface>(deviceHandle_.InterfacePtr3);

    while (!workManagerDATARecvQuite_)
    {
        ret = this->GetProtocolData(tmpData, 100, WORK_MANAGER_TYPE_DATA);
        if (ret != FW_SUCCESS) {
            continue;
        }

        switch (tmpData.devId) {

            /* 调用对应设备的转发接口 */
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

            case DeviceIdType_e::DEVICE_ID_IF1_BOARD: {
                ret = interface1Device->SetProtocolDataPos(tmpData);
                if (ret != FW_SUCCESS) {
                    FWLOG_WARN("Interface set protocol pos data failed!");
                }
                break;
            }

            case DeviceIdType_e::DEVICE_ID_IF2_BOARD: {
                ret = interface2Device->SetProtocolDataPos(tmpData);
                if (ret != FW_SUCCESS) {
                    FWLOG_WARN("Interface set protocol pos data failed!");
                }
                break;
            }
            
            case DeviceIdType_e::DEVICE_ID_IF3_BOARD: {
                ret = interface3Device->SetProtocolDataPos(tmpData);
                if (ret != FW_SUCCESS) {
                    FWLOG_WARN("Interface set protocol pos data failed!");
                }
                break;
            }

            case DeviceIdType_e::DEVICE_ID_MASTER_CTRL: {
                ret = ctrlDevice->SetProtocolDataPos(tmpData);
                if (ret != FW_SUCCESS) {
                    FWLOG_WARN("Master ctrl set protocol pos data failed!");
                }

                break;
            }

        }
    }
}



IMPLEMENT_SINGLETON(WorkManager)