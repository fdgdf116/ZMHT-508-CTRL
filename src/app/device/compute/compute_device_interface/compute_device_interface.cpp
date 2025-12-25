/**
 * @file    compute_device_interface.cpp
 * @brief   接口板设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#include "compute_device_interface.hpp"

#include <thread>
#include <chrono>
#include "thread.hpp"


/**
 * @brief 构造函数
 */
ComputeDeviceInterface::ComputeDeviceInterface() : InterfaceThread_(nullptr),
                                                InterfaceThreadQuite_(true)
{
    manufacturer = "ZMVision Technology";
    model = "Interface Board";
    version = "";
    sn = "";
    status = DEVICE_STATUS_UNKNOW;
    
    duartUnique_ = std::make_unique<hardware::Duart>(0, false);
    if (!duartUnique_) {
        FWLOG_ERROR("duartUnique_ make failed!");
    }

    dataQueue_ = std::make_unique<BlockQueue<UpperDataProtocolType_t>>(INTERFACE_PRO_DATA_QUEUE_SIZE);
    if (!dataQueue_) {
        FWLOG_ERROR("dataQueue_ make failed!");
    }

}

/**
 * @brief 析构函数
 */
ComputeDeviceInterface::~ComputeDeviceInterface()
{
    manufacturer.clear();
    model.clear();
    version.clear();
    sn.clear();
    status = DEVICE_STATUS_UNKNOW;
}

/**
 * @brief Open()
 */
int ComputeDeviceInterface::Open()
{
    int ret = FW_SUCCESS;

    do {

        /* 初始化回调函数表 */
        interfaceMap_ = {
            { INTERFACE_CMD_START_PHOTO,            &ComputeDeviceInterface::InterfaceStartPhoto },
            { INTERFACE_CMD_PHOTO_MODE_SELECT,      &ComputeDeviceInterface::InterfacePhotoModeSelect },
            { INTERFACE_CMD_PHOTO_KB_CALIB_ENABLE,  &ComputeDeviceInterface::InterfaceKbCalibEnable },
            { INTERFACE_CMD_PHOTO_TDI_CALIB_ENABLE, &ComputeDeviceInterface::InterfaceTDICalibEnable },
            { INTERFACE_CMD_PHOTO_CALIBE_ENABLE,    &ComputeDeviceInterface::InterfaceCalibEnable },
            { INTERFACE_CMD_PHOTO_FRAME_EXT,        &ComputeDeviceInterface::InterfacePhotoFrameExt },
            { INTERFACE_CMD_PHOTO_CHANNEL_SELECT,   &ComputeDeviceInterface::InterfacePhotoChannelSelect },
            { INTERFACE_CMD_PHOTO_TRIGGER_CYCLE_SELECT, &ComputeDeviceInterface::InterfacePhotoTriggerCycleSelect },
            { INTERFACE_CMD_PHOTO_TRIGGER_CYCLE_FIXED, &ComputeDeviceInterface::InterfacePhotoTriggerCycleFixed },
        };

        ret = duartUnique_->Init(COMPUTE_DEV_INTERFACE_BAUD);
        if (ret != 0) {
            FWLOG_ERROR("hardware::Duart Init failed!");
            ret = FW_ERROR;
            break;
        }

        InterfaceThread_ = new std::thread(std::bind(&ComputeDeviceInterface::InterfaceThread, this));
        if (!InterfaceThread_) {
            FWLOG_ERROR("Thread InterfaceThread create failed!");
            ret = FW_ERROR;
            break;
        } else {
            InterfaceThreadQuite_ = false;
        }


        FWLOG_INFO("Start init compute device Interface Resources success.");
        status = DEVICE_STATUS_NORMAL;

    } while (0);

    return ret;
}


/**
 * @brief Close()
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceInterface::Close()
{
    InterfaceThreadQuite_ = true;
    DestoryThread(InterfaceThread_);
    FWLOG_INFO("Start release compute device Interface Resources.");
    return 0;
}

/**
 * @brief Read()
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceInterface::Read(void *buf, size_t len, int timeout)
{
    FWLOG_WARN("No support Read");
    return 0;
}

/**
 * @brief Write()
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceInterface::Write(void *buf, size_t len, int timeout)
{
    FWLOG_WARN("No support Write");
    return 0;
}

/**
 * @brief Ctrl()
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceInterface::Ctrl(uint8_t cmd, void *argv, int len)
{
    FWLOG_WARN("No support Ctrl");
    return 0;
}


/**
 * @brief 写入协议数据
 * @param [in] data: 协议数据
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceInterface::SetProtocolData(UpperDataProtocolType_t &data)
{
    int ret = FW_SUCCESS;

    do {

        if (!dataQueue_) {
            FWLOG_ERROR("The dataQueue_ is nullptr!");
            ret = FW_ERROR;
            break;
        }

        if (dataQueue_->full()) {
            UpperDataProtocolType_t tmpData;
            dataQueue_->wait(tmpData);
            FWLOG_WARN("The dataQueue_ is overflow!");
        }

        dataQueue_->push_back(data);

    } while (0);

    return ret;
}



/**
 * @brief 接口板线程
 */
void ComputeDeviceInterface::InterfaceThread(void)
{
    bool res = false;
    UpperDataProtocolType_t protocolData = {0};


    while (!InterfaceThreadQuite_) {   

        /* 等待投递数据 */
        res = dataQueue_->wait_for(protocolData, 200);
        if (!res) {
            continue;
        }

        /* 根据命令ID执行对应回调函数 */
        auto it = interfaceMap_.find((InterfaceCtrlCMDIdType_e)protocolData.cmdId);
        if(it != interfaceMap_.end()){
            InterfaceCallback function = it->second;
            if(function != NULL){

#if COMPUTE_DEVICE_INTERFACE_DEBUG_EN
                FWLOG_INFO("Head    :%04X", protocolData.head);
                FWLOG_INFO("Count   :%04X", protocolData.count);
                FWLOG_INFO("Len     :%02X", protocolData.len);
                FWLOG_INFO("DevId   :%02X", protocolData.devId);
                FWLOG_INFO("CmdId   :%04X", protocolData.cmdId);
                FWLOG_INFO("CheckSum:%02X", protocolData.checkSum);
                FWLOG_INFO_HEX((char *)protocolData.frame.data(), protocolData.frame.size());
#endif

                function(protocolData, this);
            } else {
                FWLOG_ERROR("The %04X cmd callback function is nullptr!", protocolData.cmdId);
                continue;
            }

        } else {
            FWLOG_ERROR("Can't find %04X match callback functin!", protocolData.cmdId);
            continue;
        }
    }
}



/**
 * @brief 选择相机
 * @param [in] index: 相机编号 0-2
 */
int ComputeDeviceInterface::InterfaceSelectPhoto(int index)
{
    int ret = FW_SUCCESS;

    do {

        ret = duartUnique_->Write_Reg(0x20, index);
        if (ret < 0) {
            FWLOG_ERROR("Duart write reg addr(0x20) value(%d) failed!", index);
            ret = FW_ERROR;
            break;
        }

        ret = FW_SUCCESS;

    } while (0);

    return ret;
}

/**
 * @brief 命令发送
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceInterface::InterfaceCmdSend()
{
#define CMD_NUM 2

    int ret = FW_SUCCESS;
    const char *cmd[CMD_NUM] = {"sem 2", "set 100"};


    char recv[16];
    for(int i = 0; i < CMD_NUM; i++){
        ret = duartUnique_->WriteNoBlock(cmd[i],strlen(cmd[i]));
        if(ret < 0){
            FWLOG_ERROR("Duart Send failed %d", ret);
            ret = FW_ERROR;
            break;
        }

        duartUnique_->ReadWithBlock(recv, sizeof(recv) - 1);
        if(strcmp(recv, "ok") != 0){
            FWLOG_ERROR("Duart photo ack error!");
            ret = FW_ERROR;
            break;
        }
    }

    return ret;
}


/**
 * @brief 开始相机采集回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfaceStartPhoto(UpperDataProtocolType_t &data, void *userData)
{
    FWLOG_INFO("The InterfaceStartPhoto callback enter!");

    ComputeDeviceInterface *computeInterface = (ComputeDeviceInterface *)userData;

    uint8_t cmd = data.frame.at(8);

    do {    

        if (cmd == 0x01) {
           computeInterface->InterfaceSelectPhoto(0);
           computeInterface->InterfaceCmdSend();
           usleep(20 * 1000);

            computeInterface->InterfaceSelectPhoto(1);
           computeInterface->InterfaceCmdSend();
           usleep(20 * 1000);

           computeInterface->InterfaceSelectPhoto(2);
           computeInterface->InterfaceCmdSend();

        } else {

        }



    } while (0);

}

/**
 * @brief 相机模式选择回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfacePhotoModeSelect(UpperDataProtocolType_t &data, void *userData)
{

}

/**
 * @brief KB矫正使能回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfaceKbCalibEnable(UpperDataProtocolType_t &data, void *userData)
{

}

/**
 * @brief TDI矫正使能回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfaceTDICalibEnable(UpperDataProtocolType_t &data, void *userData)
{

}

/**
 * @brief 矫正开关回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfaceCalibEnable(UpperDataProtocolType_t &data, void *userData)
{

}

/**
 * @brief 图传下传通道图像抽帧比回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfacePhotoFrameExt(UpperDataProtocolType_t &data, void *userData)
{

}


/**
 * @brief 图传下传通道相机选择回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfacePhotoChannelSelect(UpperDataProtocolType_t &data, void *userData)
{

}

/**
 * @brief 外触发行周期选择回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfacePhotoTriggerCycleSelect(UpperDataProtocolType_t &data, void *userData)
{

}

/**
 * @brief 外触发行周期固定参数回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfacePhotoTriggerCycleFixed(UpperDataProtocolType_t &data, void *userData)
{

}