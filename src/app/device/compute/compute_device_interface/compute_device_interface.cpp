/**
 * @file    compute_device_interface.cpp
 * @brief   接口板设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#include "compute_device_interface.hpp"
#include "sensor_device_geosun.hpp"
#include "work_manager.hpp"
#include <thread>
#include <chrono>
#include <cmath>
#include <algorithm>
#include <vector>
#include <string.h>
#include <regex>
#include "thread.hpp"
#include "h_fpga.h"
#include "misc_tools.hpp"
#include "config_manager.hpp"
#include "util.h"
#include "x_hardware.h"



/**
 * @brief 构造函数
 */
ComputeDeviceInterface::ComputeDeviceInterface(int index_, bool isvirtual_, int interfaceId) : InterfaceThread_(nullptr),
                                                InterfaceThreadQuite_(true),
                                                InterfacePosThread_(nullptr),
                                                InterfacePosThreadQuite_(true),
                                                interfaceId_(interfaceId)
{
    manufacturer = "ZMVision Technology";
    model = "Interface Board";
    version = "";
    sn = "";
    status = DEVICE_STATUS_UNKNOW;
    index = index_;
    isvirtual = isvirtual_;
    posAssistDataTranEn = false;
    kbParamFileTranEn = false;
    powerUpOrDown = false;


    /* 获取对应焦面板C2C基地址 */
    switch(interfaceId_) {
        case DEVICE_ID_IF1_BOARD: curInterfaceBaseAddr_ = INTERFACE_1_BASE_ADDR; break;
        case DEVICE_ID_IF2_BOARD: curInterfaceBaseAddr_ = INTERFACE_2_BASE_ADDR; break;
        case DEVICE_ID_IF3_BOARD: curInterfaceBaseAddr_ = INTERFACE_3_BASE_ADDR; break;
        default: { 
            FWLOG_ERROR("Invalid interfaceID:%d, Used default interface 1!", interfaceId_); 
            curInterfaceBaseAddr_ = INTERFACE_1_BASE_ADDR; 
            break;
        }
    }

    system_ctrl_virtual_addr =  hardware::MapAddrPhy2Vir(curInterfaceBaseAddr_ + SYSTEM_CTRL_BASE_ADDR, SYSTEM_CTRL_BASE_SIZE);
    if (!system_ctrl_virtual_addr) {
        FWLOG_ERROR("MapAddrPhy2Vir system ctrl map failed!");
    }

    pos_data_virtual_addr = hardware::MapAddrPhy2Vir(curInterfaceBaseAddr_ + POS_DATA_BASE_ADDR, POS_DATA_BASE_SIZE);
    if (!pos_data_virtual_addr) {
        FWLOG_ERROR("MapAddrPhy2Vir pos data map failed!");
    }

    
    duartUnique_ = std::make_unique<hardware::Duart>(index + 1, isvirtual);
    if (!duartUnique_) {
        FWLOG_ERROR("duartUnique_ make failed!");
    }


    dataQueue_ = std::make_unique<BlockQueue<UpperDataProtocolType_t>>(INTERFACE_PRO_DATA_QUEUE_SIZE);
    if (!dataQueue_) {
        FWLOG_ERROR("dataQueue_ make failed!");
    }

    posQueue_ = std::make_unique<BlockQueue<UpperDataProtocolType_t>>(INTERFACE_PRO_POS_DATA_QUEUE_SIZE);
    if (!posQueue_) {
        FWLOG_ERROR("posQueue_ make failed!");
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


    if (system_ctrl_virtual_addr) {
        hardware::UnMapAddrPhy2Vir(system_ctrl_virtual_addr, SYSTEM_CTRL_BASE_SIZE);
    }

    if (pos_data_virtual_addr) {
        hardware::UnMapAddrPhy2Vir(pos_data_virtual_addr, POS_DATA_BASE_SIZE);
    }
    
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
            { INTERFACE_CMD_START_PHOTO,                &ComputeDeviceInterface::InterfaceStartPhoto },
            { INTERFACE_CMD_PHOTO_MODE_SELECT,          &ComputeDeviceInterface::InterfacePhotoModeSelect },
            { INTERFACE_CMD_PHOTO_CALIBE_ENABLE,        &ComputeDeviceInterface::InterfaceCalibEnable },
            { INTERFACE_CMD_PHOTO_TDI_DIRECTION,        &ComputeDeviceInterface::InterfaceTdiDirection },

            { INTERFACE_CMD_PHOTO_FRAME_EXT_CTRL,       &ComputeDeviceInterface::InterfacePhotoFrameExt },
            { INTERFACE_CMD_PHOTO_FRAME_EXT_AI,         &ComputeDeviceInterface::InterfacePhotoFrameExt },

            { INTERFACE_CMD_TELEMETRY,                  &ComputeDeviceInterface::InterfaceGetTelemetry },

            { INTERFACE_CMD_INTERNAL_POWER_UP,          &ComputeDeviceInterface::InterfacePowerUp },
            { INTERFACE_CMD_INTERNAL_POWER_DOWN,        &ComputeDeviceInterface::InterfacePowerDown },

            { INTERFACE_CMD_INTERNAL_SET_CAMERA_EXP,    &ComputeDeviceInterface::InterfaceSetCameraExp },
            { INTERFACE_CMD_INTERNAL_CAMERA_DEBUG_MODE, &ComputeDeviceInterface::InterfaceSetCameraDebugMode },
            { INTERFACE_CMD_INTERNAL_CAMERA_SEM_MODE,   &ComputeDeviceInterface::InterfaceSetCameraSemMode },

        };

        interfacePosMap_ = {
            { INTERFACE_CMD_MES_WS_RAW_SEND,            &ComputeDeviceInterface::InterfaceMesWsRawSend },
            { INTERFACE_CMD_MES_GNSS_FORMAT_SEND,       &ComputeDeviceInterface::InterfaceMesGnssFormatSend },
            { INTERFACE_CMD_MES_POS_RES_SEND,           &ComputeDeviceInterface::InterfaceMesPosResSend },
        };


        InterfaceThread_ = new std::thread(std::bind(&ComputeDeviceInterface::InterfaceThread, this));
        if (!InterfaceThread_) {
            FWLOG_ERROR("Thread InterfaceThread create failed!");
            ret = FW_ERROR;
            break;
        } else {
            InterfaceThreadQuite_ = false;
        }


        InterfacePosThread_ = new std::thread(std::bind(&ComputeDeviceInterface::InterfacePosThread, this));
        if (!InterfacePosThread_) {
            FWLOG_ERROR("Thread InterfacePosThread create failed!");
            ret = FW_ERROR;
            break;
        } else {
            InterfacePosThreadQuite_ = false;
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
    InterfacePosThreadQuite_ = true;
    DestoryThread(InterfaceThread_);
    DestoryThread(InterfacePosThread_);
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
 * @brief 写入协议POS数据
 * @param [in] data: 协议数据
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceInterface::SetProtocolDataPos(UpperDataProtocolType_t &data)
{
    int ret = FW_SUCCESS;

    do {

        if (!posQueue_) {
            FWLOG_ERROR("The posQueue_ is nullptr!");
            ret = FW_ERROR;
            break;
        }

        if (posQueue_->full()) {
            UpperDataProtocolType_t tmpData;
            posQueue_->wait(tmpData);
            FWLOG_WARN("The posQueue_ is overflow!");
        }

        posQueue_->push_back(data);

    } while (0);

    return ret;
}


/**
 * @brief KB文件传输
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceInterface::InterfaceKbFileTrans(void)
{

    int ret = FW_SUCCESS;

    KbFileConfigType_t config = {};
    std::string Cam1KbFilePath = "";
    std::string Cam2KbFilePath = "";
    std::string Cam3KbFilePath = "";

    do {

        ret = ConfigManager::ReadKbCalibFileConfig(config);
        if (ret != FW_SUCCESS) {
            FWLOG_ERROR("Can't read kb file path info!");
            ret = FW_ERROR;
            break;
        }

        switch (interfaceId_) {
            case DEVICE_ID_IF1_BOARD: {
                Cam1KbFilePath = config.interface1.Camera1KbFilePath;
                Cam2KbFilePath = config.interface1.Camera2KbFilePath;
                Cam3KbFilePath = config.interface1.Camera3KbFilePath;
                break;
            }
            
            case DEVICE_ID_IF2_BOARD: {
                Cam1KbFilePath = config.interface2.Camera1KbFilePath;
                Cam2KbFilePath = config.interface2.Camera2KbFilePath;
                Cam3KbFilePath = config.interface2.Camera3KbFilePath;
                break;
            };

            case DEVICE_ID_IF3_BOARD: {
                Cam1KbFilePath = config.interface3.Camera1KbFilePath;
                Cam2KbFilePath = config.interface3.Camera2KbFilePath;
                Cam3KbFilePath = config.interface3.Camera3KbFilePath;
                break;
            };
        }

        if (!SendKBcalib(Cam1KbFilePath.c_str(), curInterfaceBaseAddr_ + KB_CALIB_1_BASE_ADDR)) {
            FWLOG_WARN("Interface send camera 1 kb calib file failed!");
        } else {
            FWLOG_INFO("Interface send camera 1 kb calib file success!");
        }

        if (!SendKBcalib(Cam2KbFilePath.c_str(), curInterfaceBaseAddr_ + KB_CALIB_2_BASE_ADDR)) {
            FWLOG_WARN("Interface send camera 2 kb calib file failed!");
        } else {
            FWLOG_INFO("Interface send camera 2 kb calib file success!");
        }

        if (!SendKBcalib(Cam3KbFilePath.c_str(), curInterfaceBaseAddr_ + KB_CALIB_3_BASE_ADDR)) {
            FWLOG_WARN("Interface send camera 3 kb calib file failed!");
        } else {
            FWLOG_INFO("Interface send camera 3 kb calib file success!");
        }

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
                WorkManager::GetInstance()->ProcessCMDResponse(protocolData, CMD_RESPONSE_INVALID_CMD);
                continue;
            }

        } else {
            FWLOG_ERROR("Can't find %04X match callback functin!", protocolData.cmdId);
            WorkManager::GetInstance()->ProcessCMDResponse(protocolData, CMD_RESPONSE_INVALID_CMD);
            continue;
        }
    }
}



/**
 * @brief 接口板POS数据处理线程
 */
void ComputeDeviceInterface::InterfacePosThread(void)
{
    bool res = false;
    UpperDataProtocolType_t protocolData = {0};


    while (!InterfacePosThreadQuite_) {   

        /* 等待投递数据 */
        res = posQueue_->wait_for(protocolData, 200);
        if (!res) {
            continue;
        }


        if (this->powerUpOrDown == false) {
#if COMPUTE_DEVICE_INTERFACE_DEBUG_EN
            FWLOG_ERROR("The interface %02x is not connect, please check power up!", this->interfaceId_);
#endif
            continue;
        }

        if (!this->posAssistDataTranEn) {
            // 辅助数据传输未使能，直接退出
            continue;
        }

        /* 根据命令ID执行对应回调函数 */
        auto it = interfacePosMap_.find((InterfaceCtrlPosDataIdType_e)protocolData.cmdId);
        if(it != interfacePosMap_.end()){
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
#if 0
                /**
                 * @note POS数据作为内部转发的数据，不需要回复上位机
                 */
                WorkManager::GetInstance()->ProcessCMDResponse(protocolData, CMD_RESPONSE_INVALID_CMD);
#endif
                continue;
            }

        } else {
           
            FWLOG_ERROR("Can't find %04X match callback functin!", protocolData.cmdId);
#if 0
            WorkManager::GetInstance()->ProcessCMDResponse(protocolData, CMD_RESPONSE_INVALID_CMD);
#endif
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
        uint32_t value = index;

        memcpy((char *)system_ctrl_virtual_addr + 0x20, &value, sizeof(uint32_t));

    } while (0);

    return ret;
}

/**
 * @brief 命令发送
 * @param [in] cmd: 存放命令字符串的指针数组
 * @param [in] size: 数组大小
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceInterface::InterfaceCmdSend(const char *cmd[], size_t size)
{
    int ret = FW_SUCCESS;

    char recv[4096] = {0};
    for(size_t i = 0; i < size; i++){
        ret = duartUnique_->WriteNoBlock(cmd[i],strlen(cmd[i]));
        if(ret < 0){
            FWLOG_ERROR("Duart Send failed %d", ret);
            ret = FW_ERROR;
            break;
        }

        memset(recv, 0x00, sizeof(recv));
        duartUnique_->ReadWithBlock(recv, sizeof(recv) - 1, 500);

        FWLOG_INFO("Get camera recv:%s", recv);

        if(!StrContains(recv, "OK")){
            FWLOG_ERROR("Duart photo ack error!");
            ret = FW_ERROR;
            break;
        }

        FWLOG_INFO("Camera config success:%s", cmd[i]);
    }

    return ret;
}

/**
 * @brief 获取相机触发模式命令发送
 * @param [out] triggerMode: 参考CameraTriggerModeType_e枚举定义
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceInterface::InterfaceCmdSendGetTriggerMode(int &triggerMode)
{
    int ret = FW_SUCCESS;

    char recv[4096] = {0};
    const char * cmd = "get sem\r";
    int value = 0;

    do {
        ret = duartUnique_->WriteNoBlock(cmd,strlen(cmd));
        if(ret < 0){
            FWLOG_ERROR("Duart Send failed %d", ret);
            ret = FW_ERROR;
            break;
        }

        memset(recv, 0x00, sizeof(recv));
        duartUnique_->ReadWithBlock(recv, sizeof(recv) - 1, 500);

        if (sscanf(recv, "get sem\r%d\rOK>", &value) != 1) {
            FWLOG_WARN("Can't parse camera sem value!");
            ret = FW_ERROR;
            break;
        }

        triggerMode = (value == 2) ? CAMERA_TRIGGER_INTERNAL : CAMERA_TRIGGER_EXTERNAL;

    } while (0);

    return ret;
}

/**
 * @brief 获取相机曝光时间命令发送
 * @param [out] expTime: 曝光时间，单位us
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceInterface::InterfaceCmdSendGetExpTime(int &expTime)
{
    int ret = FW_SUCCESS;

    char recv[4096] = {0};
    const char * cmd = "get set\r";
    int value = 0;

    do {
        ret = duartUnique_->WriteNoBlock(cmd,strlen(cmd));
        if(ret < 0){
            FWLOG_ERROR("Duart Send failed %d", ret);
            ret = FW_ERROR;
            break;
        }

        memset(recv, 0x00, sizeof(recv));
        duartUnique_->ReadWithBlock(recv, sizeof(recv) - 1, 500);

        if (sscanf(recv, "get set\r%d\rOK>", &value) != 1) {
            FWLOG_WARN("Can't parse camera exp value!");
            ret = FW_ERROR;
            break;
        }

        expTime = value;

    } while (0);

    return ret; 
}


/**
 * @brief 获取相机图像工作模式命令发送
 * @param [out] workMode: 参考CameraPhotoWorkModeType_e枚举定义
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceInterface::InterfaceCmdSendGetWorkMode(int &workMode)
{
    int ret = FW_SUCCESS;

    char recv[4096] = {0};
    const char * cmd = "get svm\r";
    int value = 0;

    do {
        ret = duartUnique_->WriteNoBlock(cmd,strlen(cmd));
        if(ret < 0){
            FWLOG_ERROR("Duart Send failed %d", ret);
            ret = FW_ERROR;
            break;
        }

        memset(recv, 0x00, sizeof(recv));
        duartUnique_->ReadWithBlock(recv, sizeof(recv) - 1, 500);

        if (sscanf(recv, "get svm\r%d\rOK>", &value) != 1) {
            FWLOG_WARN("Can't parse camera svm value!");
            ret = FW_ERROR;
            break;
        }

        workMode = value;

    } while (0);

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

    uint8_t cmd = 0;
    uint32_t value = 0;
    CMDResponseErrCodeType_e errCode = CMD_RESPONSE_SUCCESS;

    do {    
        
        try {
            cmd = data.frame.at(8);
        } catch(...) {
            FWLOG_ERROR("The InterfaceStartPhoto cmd parse failed!");
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }
        
        if (computeInterface->powerUpOrDown == false) {
            FWLOG_ERROR("The interface %02x is not connect, please check power up!", computeInterface->interfaceId_);
            errCode = CMD_RESPONSE_INTERFACE_BOARD_NOT_CONNECTED;
            break;
        }

        if (cmd == 0x01) {

            CameraConfigType_t config;
            int ret = ConfigManager::ReadCameraConfig(config);
            if (ret != FW_SUCCESS) {
                FWLOG_ERROR("Can't read camera config failed!");
                errCode = CMD_RESPONSE_CAMERA_CONFIG_VISIT_FAILED;
                break;
            }

            switch (computeInterface->interfaceId_) {
                case DEVICE_ID_IF1_BOARD: {
                    if (!(config.camera[0].triggerMode == config.camera[1].triggerMode && config.camera[1].triggerMode == config.camera[2].triggerMode)) 
                    {
                        errCode = CMD_RESPONSE_CAMERA_TRIGGER_DIFFERENT;
                        ret = FW_ERROR;
                    }

                    break;
                }
                case DEVICE_ID_IF2_BOARD: {
                    if (!(config.camera[3].triggerMode == config.camera[4].triggerMode && config.camera[4].triggerMode == config.camera[5].triggerMode)) 
                    {
                        errCode = CMD_RESPONSE_CAMERA_TRIGGER_DIFFERENT;
                        ret = FW_ERROR;
                    }

                    break;
                }
                case DEVICE_ID_IF3_BOARD: {
                    if (!(config.camera[6].triggerMode == config.camera[7].triggerMode)) 
                    {
                        errCode = CMD_RESPONSE_CAMERA_TRIGGER_DIFFERENT;
                        ret = FW_ERROR;
                    }

                    break;
                }
            }

            // 如果配置中的触发模式不一致，不进入采集
            if (ret != FW_SUCCESS) {
                FWLOG_ERROR("The camera trigger mode differente!");
                break;
            }

            computeInterface->SetInterfaceFpgaStartReg();

            /**< 开启辅助数据传输 */
            computeInterface->posAssistDataTranEn = true;

        } else {
            computeInterface->SetInterfaceFpgaStopReg();

            /**< 关闭辅助数据传输 */
            computeInterface->posAssistDataTranEn = false;

        }



    } while (0);
    WorkManager::GetInstance()->ProcessCMDResponse(data, errCode);

}

/**
 * @brief 相机模式选择回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfacePhotoModeSelect(UpperDataProtocolType_t &data, void *userData)
{
    FWLOG_INFO("The InterfacePhotoModeSelect callback enter!");

    ComputeDeviceInterface *computeInterface = (ComputeDeviceInterface *)userData;
    uint8_t cmd = 0;
    uint32_t value = 0;
    CMDResponseErrCodeType_e errCode = CMD_RESPONSE_SUCCESS;

    do {    

        try {
            cmd = data.frame.at(8);
        } catch(...) {
            FWLOG_ERROR("The InterfacePhotoModeSelect cmd parse failed!");
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }

        if (computeInterface->powerUpOrDown == false) {
            FWLOG_ERROR("The interface %02x is not connect, please check power up!", computeInterface->interfaceId_);
            errCode = CMD_RESPONSE_INTERFACE_BOARD_NOT_CONNECTED;
            break;
        }

        if (cmd == 0x00) {  // 00: 面阵图像
            value = 0x02;
            memcpy((char *)computeInterface->system_ctrl_virtual_addr + 0x30, &value, sizeof(uint32_t));

            /**
             * @note 面阵图像关闭ROI模式，全分辨率输出
             */
            for (int i = 0; i < 3; i++) {
                computeInterface->InterfaceSelectPhoto(i);

                const char *sendBuf[] = { "srim 0\r", "wus\r" };
                int ret = computeInterface->InterfaceCmdSend(sendBuf, ARRAY_SIZE(sendBuf));
                if (ret != FW_SUCCESS) {
                    FWLOG_WARN("Set interface %d camera srim param failed!", i);

                    // 焦面板3的相机3默认不接，不上报焦面板3的相机3异常信息
                    if (computeInterface->interfaceId_ == DEVICE_ID_IF3_BOARD && i == 2) {
                        continue;
                    }

                    CMDResponseErrCodeType_e camError = computeInterface->GetCameraResponseErrorCode(i + 1);
                    WorkManager::GetInstance()->ProcessCMDResponse(data, camError);
                } 
            }

            // 设置图像宽度
            computeInterface->SetInterfaceFpgaImageWHReg(INTERFACE_IMAGE_MATRIX_MODE);

        } else if(cmd == 0x01 || cmd == 0x02){ // 01:TDI-35图像 02: TDI-64图像
            value = 0x01;
            memcpy((char *)computeInterface->system_ctrl_virtual_addr + 0x30, &value, sizeof(uint32_t));

            /**
             * @note 配置TDI模式输出原图还是处理图
             */
            value = 0x01;
            memcpy((char *)computeInterface->system_ctrl_virtual_addr + 0x100, &value, sizeof(uint32_t));

            char CameraRoiCmd[64] = {0};
            snprintf(CameraRoiCmd, sizeof(CameraRoiCmd), "sril 1900 %d\r", (cmd == 0x01) ? (1900 + 35 - 1) : (1900 + 64 -1));

            for (int i = 0; i < 3; i++) {
                computeInterface->InterfaceSelectPhoto(i);

                /**
                 * @note 1. 设置图像模式为正常模式, 相机开启ROI测试图像模式有bug
                 *       2. 设置ROI模式开启
                 *       3. 设置ROI模式开窗宽度
                 */
                const char *sendBuf[] = { "svm 0\r", "srim 1\r", CameraRoiCmd, "wus\r" };
                int ret = computeInterface->InterfaceCmdSend(sendBuf, ARRAY_SIZE(sendBuf));
                if (ret != FW_SUCCESS) {
                    FWLOG_WARN("Set interface %d camera srim param failed!", i);

                    // 焦面板3的相机3默认不接，不上报焦面板3的相机3异常信息
                    if (computeInterface->interfaceId_ == DEVICE_ID_IF3_BOARD && i == 2) {
                        continue;
                    }
                    
                    CMDResponseErrCodeType_e camError = computeInterface->GetCameraResponseErrorCode(i + 1);
                    WorkManager::GetInstance()->ProcessCMDResponse(data, camError);
                }    
            }

            computeInterface->SetInterfaceFpgaImageWHReg((cmd == 0x01) ? INTERFACE_IMAGE_TDI_35_MODE : INTERFACE_IMAGE_TDI_64_MODE);

        } else {
            FWLOG_ERROR("InterfacePhotoModeSelect unknow cmd value:%02x", cmd);
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }



    } while (0);
    WorkManager::GetInstance()->ProcessCMDResponse(data, errCode);
}

/**
 * @brief KB矫正使能回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfaceCalibEnable(UpperDataProtocolType_t &data, void *userData)
{
    FWLOG_INFO("The InterfaceCalibEnable callback enter!");
    
    ComputeDeviceInterface *computeInterface = (ComputeDeviceInterface *)userData;
    uint8_t cmd = 0;
    uint32_t value = 0;
    CMDResponseErrCodeType_e errCode = CMD_RESPONSE_SUCCESS;

    int ret = FW_SUCCESS;

    do {    

        try {
            cmd = data.frame.at(8);
        } catch(...) {
            FWLOG_ERROR("The InterfaceCalibEnable cmd parse failed!");
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }

        if (computeInterface->powerUpOrDown == false) {
            FWLOG_ERROR("The interface %02x is not connect, please check power up!", computeInterface->interfaceId_);
            errCode = CMD_RESPONSE_INTERFACE_BOARD_NOT_CONNECTED;
            break;
        }

        if (cmd == 0x01) { // TDI矫正
            value = 0x11;
            memcpy((char *)computeInterface->system_ctrl_virtual_addr + 0x34, &value, sizeof(uint32_t));

        } else if (cmd == 0x02) { // KB矫正

#if COMPUTE_DEVICE_INTERFACE_KB_TURN_EN

            if (computeInterface->kbParamFileTranEn == true) {
                ret = computeInterface->InterfaceKbFileTrans();
                if (ret != FW_SUCCESS) {
                    FWLOG_ERROR("Interface %02x Kb file trans failed!", computeInterface->interfaceId_);
                    errCode = CMD_RESPONSE_INTERFACE_BOARD_KB_TRAN_ERROR;
                    break;
                }
                computeInterface->kbParamFileTranEn = false;
            }
#endif
            value = 0x22;
            memcpy((char *)computeInterface->system_ctrl_virtual_addr + 0x34, &value, sizeof(uint32_t));

        } else if(cmd == 0x00){ //关闭校正
            value = 0x33;
            memcpy((char *)computeInterface->system_ctrl_virtual_addr + 0x34, &value, sizeof(uint32_t));

        } else {
            FWLOG_ERROR("InterfaceKbCalibEnable unknow cmd value:%02x", cmd);
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }

    } while (0);
    WorkManager::GetInstance()->ProcessCMDResponse(data, errCode);
}



/**
 * @brief TDI推扫方向回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfaceTdiDirection(UpperDataProtocolType_t &data, void *userData)
{
    FWLOG_INFO("The InterfaceTdiDirection callback enter!");
    
    ComputeDeviceInterface *computeInterface = (ComputeDeviceInterface *)userData;
    uint8_t cmd = 0;
    uint32_t value = 0;
    CMDResponseErrCodeType_e errCode = CMD_RESPONSE_SUCCESS;

    int ret = FW_SUCCESS;

    do {    

        try {
            cmd = data.frame.at(8);
        } catch(...) {
            FWLOG_ERROR("The InterfaceCalibEnable cmd parse failed!");
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }

        if (computeInterface->powerUpOrDown == false) {
            FWLOG_ERROR("The interface %02x is not connect, please check power up!", computeInterface->interfaceId_);
            errCode = CMD_RESPONSE_INTERFACE_BOARD_NOT_CONNECTED;
            break;
        }

        if (cmd != 0 && cmd != 1) {
            FWLOG_ERROR("Invalid tdi direction param [%d], 0:Positive TDI, 1:Reverse TDI", cmd);
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }

        if (cmd == 0) { // 正向推扫
            value = 0;
            memcpy((char *)computeInterface->system_ctrl_virtual_addr + 0xAC, &value, sizeof(uint32_t));

        } else if (cmd == 1) { // 反向推扫
            value = 1;
            memcpy((char *)computeInterface->system_ctrl_virtual_addr + 0xAC, &value, sizeof(uint32_t));
        } else { // 无效参数，实际不会进入这里
            FWLOG_ERROR("Invalid tdi direction param [%d], 0:Positive TDI, 1:Reverse TDI", cmd);
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }

        FWLOG_INFO("Interface %02x set tdi %s direction success!", computeInterface->interfaceId_, (cmd == 0) ? "Positive" : "Reverse");

    } while (0);
    WorkManager::GetInstance()->ProcessCMDResponse(data, errCode);
}



/**
 * @brief 通过抽帧比获取抽帧比相关参数
 * @param [in] ratio: 抽帧比
 * @param [out] param: 相关参数
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceInterface::GetFrameExtParamWithRatio(InterfaceFrameExtType_e ratio, InterfaceFrameExtType_t &param)
{
    int ret = FW_SUCCESS;

    for (size_t i = 0; i < sizeof(framExtList_) / sizeof(framExtList_[0]); i++) {
        if (ratio == framExtList_[i].ratio) {
            param.ratio = framExtList_[i].ratio;
            param.PlFrameMask = framExtList_[i].PlFrameMask;
            param.PlMaskClc = framExtList_[i].PlMaskClc;
            return ret;
        }
    }

    ret = FW_ERROR;
    FWLOG_ERROR("Can't match fram ext ratio %d!", ratio);
    return ret;
}

/**
 * @brief 图传下传通道图像抽帧比回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfacePhotoFrameExt(UpperDataProtocolType_t &data, void *userData)
{
    FWLOG_INFO("The InterfacePhotoFrameExt callback enter!");
    ComputeDeviceInterface *computeInterface = (ComputeDeviceInterface *)userData;

    uint8_t frameExtRatio = 0;
    uint8_t frameChMask = 0;
    InterfaceFrameExtType_t param = {};

    std::vector<int> frameExtChNum;

    int ret = FW_SUCCESS;
    uint32_t value = 0;
    CMDResponseErrCodeType_e errCode = CMD_RESPONSE_SUCCESS;


    do {

        try {
            frameExtRatio = data.frame.at(8);
            frameChMask = data.frame.at(9);
        } catch(...) {
            FWLOG_ERROR("The InterfacePhotoFrameExt cmd parse failed!");
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }

        if (computeInterface->powerUpOrDown == false) {
            FWLOG_ERROR("The interface %02x is not connect, please check power up!", computeInterface->interfaceId_);
            errCode = CMD_RESPONSE_INTERFACE_BOARD_NOT_CONNECTED;
            break;
        }

        ret = computeInterface->GetFrameExtParamWithRatio((InterfaceFrameExtType_e)frameExtRatio, param);
        if (ret != FW_SUCCESS) {
            FWLOG_ERROR("Get frame ext param failed!");
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }

        frameExtChNum.clear();

        if (data.cmdId == INTERFACE_CMD_PHOTO_FRAME_EXT_CTRL) {
            // 主控板只有通道0可以配置
            frameExtChNum.push_back(0);

        } else if (data.cmdId == INTERFACE_CMD_PHOTO_FRAME_EXT_AI) {

            for (int i = 0; i < 3; ++i) {
                uint8_t mask = 1 << i;
                if (frameChMask & mask) {
                    frameExtChNum.push_back(i + 1);
                }
            }

        } else {
            FWLOG_ERROR("Invalid param!");
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }

        for (size_t i = 0; i < frameExtChNum.size(); i++) {

            char * channelBaseAddr = (char *)computeInterface->system_ctrl_virtual_addr + ((frameExtChNum.at(i) + 1) * 0x400);

            // 抽帧使能
            value = 0x01;
            memcpy(channelBaseAddr + 0x04, &value, sizeof(uint32_t));

            // 帧掩码
            value = param.PlFrameMask;
            memcpy(channelBaseAddr + 0x08, &value, sizeof(uint32_t));

            // 掩码计算值
            value = param.PlMaskClc;
            memcpy(channelBaseAddr + 0x0C, &value, sizeof(uint32_t));
        }

    } while (0);
    WorkManager::GetInstance()->ProcessCMDResponse(data, errCode);
}



/**
 * @brief 接口板遥测获取回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfaceGetTelemetry(UpperDataProtocolType_t &data, void *userData)
{
    FWLOG_INFO("The InterfaceGetTelemetry callback enter!");
    ComputeDeviceInterface *computeInterface = (ComputeDeviceInterface *)userData;

    unsigned char telemetryBuf[256] = {0};
    UpperDataProtocolType_t telemetryProData = {0};
    int pos = 0;
    uint16_t tmp = 0;
    int crcOffset = 0;

    const uint16_t frameHead = ntohs(UPPER_NET_CMD_HEAD_TEL);
    static uint16_t countNum = 0;
    /**
     * @note 遥测数据总长103字节, 2+1+1+2+96+1
     */
    const uint8_t cmdLen = 103;
    uint8_t crc = 0;
    
    uint32_t version_value = 0;

    uint32_t CL0_Traffic = 0;
    uint32_t CL1_Traffic = 0;
    uint32_t CL2_Traffic = 0;

    uint32_t CL0_Status = 0;
    uint32_t CL1_Status = 0;
    uint32_t CL2_Status = 0;

    uint32_t VfifoFill[9] = {0};
    uint32_t GT_Traffic[7] = {0};

    uint32_t tmp_u32 = 0;
    char tmp_buf_u8[8] = {0};

    if (computeInterface->powerUpOrDown == false) {
        FWLOG_ERROR("The interface %02x is not connect, please check power up!", computeInterface->interfaceId_);
        WorkManager::GetInstance()->ProcessCMDResponse(data, CMD_RESPONSE_INTERFACE_BOARD_NOT_CONNECTED);
        return ;
    }

    /* 从指定地址中获取接口板遥测数据（按字节偏移访问寄存器） */
    char *sysCtrlBaseAddr = (char *)computeInterface->system_ctrl_virtual_addr;
    memcpy(&version_value, sysCtrlBaseAddr + 0x04, sizeof(uint32_t));
    memcpy(&CL0_Traffic, sysCtrlBaseAddr + 0x140, sizeof(uint32_t));
    memcpy(&CL1_Traffic, sysCtrlBaseAddr + 0x144, sizeof(uint32_t));
    memcpy(&CL2_Traffic, sysCtrlBaseAddr + 0x148, sizeof(uint32_t));

    memcpy(&CL0_Status, sysCtrlBaseAddr + 0x14C, sizeof(uint32_t));
    memcpy(&CL1_Status, sysCtrlBaseAddr + 0x150, sizeof(uint32_t));
    memcpy(&CL2_Status, sysCtrlBaseAddr + 0x154, sizeof(uint32_t));   

    for (size_t i = 0; i < sizeof(VfifoFill)/sizeof(VfifoFill[0]); i++) {
        memcpy(&VfifoFill[i], sysCtrlBaseAddr + 0x180 + (i * 0x04), sizeof(uint32_t));  
    }

    for (size_t i = 0; i < sizeof(GT_Traffic)/sizeof(GT_Traffic[0]); i++) {
        memcpy(&GT_Traffic[i], sysCtrlBaseAddr + ((i + 1) * 0x400) + 0x14, sizeof(uint32_t));
    }

    // 获取 fpga 版本号
    std::ostringstream oss;
    char fpga_version[8] = {0};
    oss << std::hex << std::setw(8) << std::setfill('0') << version_value;
    strncpy(fpga_version, oss.str().c_str(), sizeof(fpga_version));

    /* 组包 */
    memset(telemetryBuf, 0x0, sizeof(telemetryBuf));

    memcpy(telemetryBuf + pos, &frameHead, sizeof(uint16_t));
    pos += sizeof(uint16_t);

    crcOffset = pos;

    tmp = ntohs(countNum);
    memcpy(telemetryBuf + pos, &tmp, sizeof(uint16_t));
    pos += sizeof(uint16_t);

    memcpy(telemetryBuf + pos, &cmdLen, sizeof(uint8_t));
    pos += sizeof(uint8_t);
    memcpy(telemetryBuf + pos, &data.devId, sizeof(uint8_t));
    pos += sizeof(uint8_t);

    tmp = ntohs(data.cmdId);
    memcpy(telemetryBuf + pos, &tmp, sizeof(uint16_t));
    pos += sizeof(uint16_t);

    tmp_u32 = ntohl(CL0_Traffic);
    memcpy(telemetryBuf + pos, &tmp_u32, sizeof(uint32_t));
    pos += sizeof(uint32_t);

    tmp_u32 = ntohl(CL1_Traffic);
    memcpy(telemetryBuf + pos, &tmp_u32, sizeof(uint32_t));
    pos += sizeof(uint32_t);

    tmp_u32 = ntohl(CL2_Traffic);
    memcpy(telemetryBuf + pos, &tmp_u32, sizeof(uint32_t));
    pos += sizeof(uint32_t);

    tmp_u32 = ntohl(CL0_Status);
    memcpy(telemetryBuf + pos, &tmp_u32, sizeof(uint32_t));
    pos += sizeof(uint32_t);

    tmp_u32 = ntohl(CL1_Status);
    memcpy(telemetryBuf + pos, &tmp_u32, sizeof(uint32_t));
    pos += sizeof(uint32_t);

    tmp_u32 = ntohl(CL2_Status);
    memcpy(telemetryBuf + pos, &tmp_u32, sizeof(uint32_t));
    pos += sizeof(uint32_t);

    for (size_t i = 0; i < sizeof(VfifoFill)/sizeof(VfifoFill[0]); i++) {
        tmp_u32 = ntohl(VfifoFill[i]);
        memcpy(telemetryBuf + pos, &tmp_u32, sizeof(uint32_t));
        pos += sizeof(uint32_t);
    }

    for (size_t i = 0; i < sizeof(GT_Traffic)/sizeof(GT_Traffic[0]); i++) {
        tmp_u32 = ntohl(GT_Traffic[i]);
        memcpy(telemetryBuf + pos, &tmp_u32, sizeof(uint32_t));
        pos += sizeof(uint32_t);
    }

    // 反转下字节序，上位机不是按照网络字节顺序解析的
    for (int i = 0; i < sizeof(fpga_version); i++) {
        tmp_buf_u8[i] = fpga_version[8 - i - 1];
    }
    memcpy(telemetryBuf + pos, tmp_buf_u8, sizeof(tmp_buf_u8));
    pos += sizeof(tmp_buf_u8);

    crc = sum_crc(telemetryBuf + crcOffset, pos - crcOffset);
    memcpy(telemetryBuf + pos, &crc, sizeof(uint8_t));
    pos += sizeof(uint8_t);

    countNum ++;

    telemetryProData.frame.clear();
    telemetryProData.frame.insert(telemetryProData.frame.end(), telemetryBuf, telemetryBuf + pos);


    /**
     * @note 这里修改telemetryProData的设备ID为上位机，用于WorkManagerRecvThread能够正确转发
     *       实际telemetryProData.frame原始数据内设备ID依然是焦面板ID
     */
    telemetryProData.devId = DEVICE_ID_UPPER;

    /* 数据发送到 WorkManager */
    WorkManager::GetInstance()->SetProtocolData(telemetryProData, WORK_MANAGER_TYPE_CMD);

    
}


/**
 * @brief 设置相机曝光回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfaceSetCameraExp(UpperDataProtocolType_t &data, void *userData)
{
    FWLOG_INFO("The InterfaceSetCameraExp callback enter!");

    ComputeDeviceInterface *computeInterface = (ComputeDeviceInterface *)userData;

    uint8_t selectCamera = 0;
    uint32_t expTimeUs = 0;

    char cmdBuf[64] = {0};
    char recv[64] = {0};
    int ret = 0;

    CMDResponseErrCodeType_e errCode = CMD_RESPONSE_SUCCESS;
    std::vector<int> selectCameraVec;

    bool retPrint = true;

    do {

        try {
            selectCamera = data.frame.at(8);
            expTimeUs = (data.frame.at(9) << 24) | (data.frame.at(10) << 16) | \
                        (data.frame.at(11) << 8) | data.frame.at(12);
        } catch(...) {
            FWLOG_ERROR("The InterfaceSetCameraExp cmd parse failed!");
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }

        if (computeInterface->powerUpOrDown == false) {
            FWLOG_ERROR("The interface %02x is not connect, please check power up!", computeInterface->interfaceId_);
            errCode = CMD_RESPONSE_INTERFACE_BOARD_NOT_CONNECTED;
            break;
        }

        if (expTimeUs < 42 || expTimeUs > 50000000) {
            FWLOG_ERROR("Invalid exp time param [%d] [42 - 50000000]us", expTimeUs);
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }

        // 从selectCamera 8bit中提取哪些相机被选中
        uint32_t selectCameraBuf[8] = {0};
        for (size_t i = 0; i < 8; i++) {
            selectCameraBuf[i] = (selectCamera >> i) & 0x01;
        }

        selectCameraVec.clear();

        switch (computeInterface->interfaceId_) {
            case DEVICE_ID_IF1_BOARD: {
                for (int i = 0; i < 3; i++) {
                    if (selectCameraBuf[i] == 1) {
                        selectCameraVec.push_back(i + 1);
                    }
                }
                break;
            }
            case DEVICE_ID_IF2_BOARD: {
                for (int i = 3; i < 6; i++) {
                    if (selectCameraBuf[i] == 1) {
                        selectCameraVec.push_back(i + 1 - 3);
                    }
                }
                break;
            }
            case DEVICE_ID_IF3_BOARD: {
                for (int i = 6; i < 8; i++) {
                    if (selectCameraBuf[i] == 1) {
                        selectCameraVec.push_back(i + 1 - 6);
                    }
                }
                break;
            }
        }

        for (size_t i = 0; i < selectCameraVec.size(); i++) {
            FWLOG_INFO("Interface %02x set camera EXP select %d camera.", computeInterface->interfaceId_, selectCameraVec[i]);
        }
        
        for (size_t i = 0; i < selectCameraVec.size(); i++) {

            if (selectCameraVec[i] != 1 && selectCameraVec[i] != 2 && selectCameraVec[i] != 3) {
                FWLOG_ERROR("Select camera failed, mast select [1 2 3]!");
                WorkManager::GetInstance()->ProcessCMDResponse(data, CMD_RESPONSE_INVALID_CMD);
                retPrint = false;
                continue;
            }

            if (computeInterface->interfaceId_ == DEVICE_ID_IF3_BOARD && selectCameraVec[i] == 3) {
                FWLOG_WARN("Unsupport interface 3 camera 3!");
                WorkManager::GetInstance()->ProcessCMDResponse(data, CMD_RESPONSE_INVALID_CMD);
                retPrint = false;
                continue;
            }

            snprintf(cmdBuf, sizeof(cmdBuf), "set %d\r", expTimeUs);

#if COMPUTE_DEVICE_INTERFACE_DEBUG_EN
            FWLOG_INFO("InterfaceSetCameraExp Combination cmd:%s", cmdBuf);
#endif

            computeInterface->InterfaceSelectPhoto(selectCameraVec[i] - 1);

            const char *sendBuf[] = { cmdBuf, "wus\r" };
            ret = computeInterface->InterfaceCmdSend(sendBuf, ARRAY_SIZE(sendBuf));
            if (ret != FW_SUCCESS) {
                FWLOG_ERROR("Set interface camera param failed!");
                errCode = computeInterface->GetCameraResponseErrorCode(selectCameraVec[i]);
                WorkManager::GetInstance()->ProcessCMDResponse(data, errCode);
                retPrint = false;
                continue;
            }

            CameraConfigType_t config;
            int cameraId = 0;
            ret = ConfigManager::ReadCameraConfig(config);
            if (ret != FW_SUCCESS) {
                FWLOG_ERROR("Can't read camera config failed!");
                WorkManager::GetInstance()->ProcessCMDResponse(data, CMD_RESPONSE_CAMERA_CONFIG_VISIT_FAILED);
                retPrint = false;
                continue;
            }

            switch (computeInterface->interfaceId_) {
                case DEVICE_ID_IF1_BOARD: { cameraId = 0 + (selectCameraVec[i] - 1); break; }
                case DEVICE_ID_IF2_BOARD: { cameraId = 3 + (selectCameraVec[i] - 1); break; }
                case DEVICE_ID_IF3_BOARD: { cameraId = 6 + (selectCameraVec[i] - 1); break; }
            }

            // 内触发模式下曝光时间才有效
            if (config.camera[cameraId].triggerMode != CAMERA_TRIGGER_EXTERNAL) {
                config.camera[cameraId].expTime = expTimeUs;
            }

            ret = ConfigManager::WriteCameraConfig(config);
            if (ret != FW_SUCCESS) {
                FWLOG_ERROR("Can't write camera config failed!");
                WorkManager::GetInstance()->ProcessCMDResponse(data, CMD_RESPONSE_CAMERA_CONFIG_VISIT_FAILED);
                retPrint = false;
                continue;
            }

            FWLOG_INFO("Set interface (%d) camera (%d) exp(%d) success!", computeInterface->interfaceId_, selectCameraVec[i], expTimeUs);
        }
    } while (0);

    if (retPrint) {
        WorkManager::GetInstance()->ProcessCMDResponse(data, errCode);
    }

}


/**
 * @brief 设置相机测试模式
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfaceSetCameraDebugMode(UpperDataProtocolType_t &data, void *userData)
{
    FWLOG_INFO("The InterfaceSetCameraDebugMode callback enter!");

    ComputeDeviceInterface *computeInterface = (ComputeDeviceInterface *)userData;

    uint8_t selectCamera = 0;
    uint8_t debugMode = 0;

    char cmdBuf[64] = {0};
    char recv[64] = {0};
    int ret = 0;

    CMDResponseErrCodeType_e errCode = CMD_RESPONSE_SUCCESS;
    std::vector<int> selectCameraVec;

    bool retPrint = true;

    do {

        try {
            selectCamera = data.frame.at(8);
            debugMode = data.frame.at(9);
        } catch(...) {
            FWLOG_ERROR("The InterfaceSetCameraDebugMode cmd parse failed!");
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }

        if (computeInterface->powerUpOrDown == false) {
            FWLOG_ERROR("The interface %02x is not connect, please check power up!", computeInterface->interfaceId_);
            errCode = CMD_RESPONSE_INTERFACE_BOARD_NOT_CONNECTED;
            break;
        }

        if (debugMode < 0 || debugMode > 3) {
            FWLOG_ERROR("Invalid debug mode param [%d], 0:normal image mode, 1-3:debug image mode", debugMode);
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }

        // 从selectCamera 8bit中提取哪些相机被选中
        uint32_t selectCameraBuf[8] = {0};
        for (size_t i = 0; i < 8; i++) {
            selectCameraBuf[i] = (selectCamera >> i) & 0x01;
        }

        selectCameraVec.clear();

        switch (computeInterface->interfaceId_) {
            case DEVICE_ID_IF1_BOARD: {
                for (int i = 0; i < 3; i++) {
                    if (selectCameraBuf[i] == 1) {
                        selectCameraVec.push_back(i + 1);
                    }
                }
                break;
            }
            case DEVICE_ID_IF2_BOARD: {
                for (int i = 3; i < 6; i++) {
                    if (selectCameraBuf[i] == 1) {
                        selectCameraVec.push_back(i + 1 - 3);
                    }
                }
                break;
            }
            case DEVICE_ID_IF3_BOARD: {
                for (int i = 6; i < 8; i++) {
                    if (selectCameraBuf[i] == 1) {
                        selectCameraVec.push_back(i + 1 - 6);
                    }
                }
                break;
            }
        }

        for (size_t i = 0; i < selectCameraVec.size(); i++) {
            FWLOG_INFO("Interface %02x set camera debug mode select %d camera.", computeInterface->interfaceId_, selectCameraVec[i]);
        }

        for (size_t i = 0; i < selectCameraVec.size(); i++) {
            if (selectCameraVec[i] != 1 && selectCameraVec[i] != 2 && selectCameraVec[i] != 3) {
                FWLOG_ERROR("Select camera failed, mast select [1 2 3]!");
                WorkManager::GetInstance()->ProcessCMDResponse(data, CMD_RESPONSE_INVALID_CMD);
                retPrint = false;
                continue;
            }

            if (computeInterface->interfaceId_ == DEVICE_ID_IF3_BOARD && selectCameraVec[i] == 3) {
                FWLOG_WARN("Unsupport interface 3 camera 3!");
                WorkManager::GetInstance()->ProcessCMDResponse(data, CMD_RESPONSE_INVALID_CMD);
                retPrint = false;
                continue;
            }

            snprintf(cmdBuf, sizeof(cmdBuf), "svm %d\r", debugMode);

#if COMPUTE_DEVICE_INTERFACE_DEBUG_EN
            FWLOG_INFO("InterfaceSetCameraDebugMode Combination cmd:%s", cmdBuf);
#endif

            computeInterface->InterfaceSelectPhoto(selectCameraVec[i] - 1);

            const char *sendBuf[] = { cmdBuf, "wus\r" };
            ret = computeInterface->InterfaceCmdSend(sendBuf, ARRAY_SIZE(sendBuf));
            if (ret != FW_SUCCESS) {
                FWLOG_ERROR("Set interface camera param failed!");
                errCode = computeInterface->GetCameraResponseErrorCode(selectCameraVec[i]);
                WorkManager::GetInstance()->ProcessCMDResponse(data, errCode);
                retPrint = false;
                continue;
            }


            CameraConfigType_t config;
            int cameraId = 0;
            ret = ConfigManager::ReadCameraConfig(config);
            if (ret != FW_SUCCESS) {
                FWLOG_ERROR("Can't read camera config failed!");
                WorkManager::GetInstance()->ProcessCMDResponse(data, CMD_RESPONSE_CAMERA_CONFIG_VISIT_FAILED);
                retPrint = false;
                continue;
            }

            switch (computeInterface->interfaceId_) {
                case DEVICE_ID_IF1_BOARD: { cameraId = 0 + (selectCameraVec[i] - 1); break; }
                case DEVICE_ID_IF2_BOARD: { cameraId = 3 + (selectCameraVec[i] - 1); break; }
                case DEVICE_ID_IF3_BOARD: { cameraId = 6 + (selectCameraVec[i] - 1); break; }
            }

            config.camera[cameraId].workMode = (CameraPhotoWorkModeType_e )debugMode;

            ret = ConfigManager::WriteCameraConfig(config);
            if (ret != FW_SUCCESS) {
                FWLOG_ERROR("Can't write camera config failed!");
                WorkManager::GetInstance()->ProcessCMDResponse(data, CMD_RESPONSE_CAMERA_CONFIG_VISIT_FAILED);
                retPrint = false;
                continue;
            }

            FWLOG_INFO("Set interface (%d) camera (%d) debug mode(%d) success!", computeInterface->interfaceId_, selectCameraVec[i], debugMode);
        }
    } while(0);

    if (retPrint) {
        WorkManager::GetInstance()->ProcessCMDResponse(data, errCode);
    }
}


/**
 * @brief 设置相机触发模式
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfaceSetCameraSemMode(UpperDataProtocolType_t &data, void *userData)
{
   FWLOG_INFO("The InterfaceSetCameraSemMode callback enter!");

    ComputeDeviceInterface *computeInterface = (ComputeDeviceInterface *)userData;

    uint8_t selectCamera = 0;
    uint8_t semMode = 0;

    char cmdBuf[64] = {0};
    char recv[64] = {0};
    int ret = 0;

    CMDResponseErrCodeType_e errCode = CMD_RESPONSE_SUCCESS;
    std::vector<int> selectCameraVec;

    int retPrint = true;

    do {

        try {
            selectCamera = data.frame.at(8);
            semMode = data.frame.at(9);
        } catch(...) {
            FWLOG_ERROR("The InterfaceSetCameraSemMode cmd parse failed!");
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }

        if (computeInterface->powerUpOrDown == false) {
            FWLOG_ERROR("The interface %02x is not connect, please check power up!", computeInterface->interfaceId_);
            errCode = CMD_RESPONSE_INTERFACE_BOARD_NOT_CONNECTED;
            break;
        }


        if (semMode != 0 && semMode != 1) {
            FWLOG_ERROR("Invalid sem mode param [%d], 0:Internal Trigger mode, 1:External Trigger mode", semMode);
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }

        // 从selectCamera 8bit中提取哪些相机被选中
        uint32_t selectCameraBuf[8] = {0};
        for (size_t i = 0; i < 8; i++) {
            selectCameraBuf[i] = (selectCamera >> i) & 0x01;
        }

        selectCameraVec.clear();

        switch (computeInterface->interfaceId_) {
            case DEVICE_ID_IF1_BOARD: {
                for (int i = 0; i < 3; i++) {
                    if (selectCameraBuf[i] == 1) {
                        selectCameraVec.push_back(i + 1);
                    }
                }
                break;
            }
            case DEVICE_ID_IF2_BOARD: {
                for (int i = 3; i < 6; i++) {
                    if (selectCameraBuf[i] == 1) {
                        selectCameraVec.push_back(i + 1 - 3);
                    }
                }
                break;
            }
            case DEVICE_ID_IF3_BOARD: {
                for (int i = 6; i < 8; i++) {
                    if (selectCameraBuf[i] == 1) {
                        selectCameraVec.push_back(i + 1 - 6);
                    }
                }
                break;
            }
        }

        for (size_t i = 0; i < selectCameraVec.size(); i++) {
            FWLOG_INFO("Interface %02x set camera sem mode select %d camera.", computeInterface->interfaceId_, selectCameraVec[i]);
        }

        for (size_t i = 0; i < selectCameraVec.size(); i++) {
            if (selectCameraVec[i] != 1 && selectCameraVec[i] != 2 && selectCameraVec[i] != 3) {
                FWLOG_ERROR("Select camera failed, mast select [1 2 3]!");
                WorkManager::GetInstance()->ProcessCMDResponse(data, CMD_RESPONSE_INVALID_CMD);
                retPrint = false;
                continue;
            }

            if (computeInterface->interfaceId_ == DEVICE_ID_IF3_BOARD && selectCameraVec[i] == 3) {
                FWLOG_WARN("Unsupport interface 3 camera 3!");
                WorkManager::GetInstance()->ProcessCMDResponse(data, CMD_RESPONSE_INVALID_CMD);
                retPrint = false;
                continue;
            }

            switch (semMode) {
                case 0: {
                    snprintf(cmdBuf, sizeof(cmdBuf), "sem 2\r");
                    break;
                }
                case 1: {
                    snprintf(cmdBuf, sizeof(cmdBuf), "sem 4\r");
                    break;
                }
                default: {
                    // 默认使用内触发, 实际程序不会执行这里
                    snprintf(cmdBuf, sizeof(cmdBuf), "sem 2\r");
                    break;
                }
            }


#if COMPUTE_DEVICE_INTERFACE_DEBUG_EN
            FWLOG_INFO("InterfaceSetCameraSemMode Combination cmd:%s", cmdBuf);
#endif
            computeInterface->InterfaceSelectPhoto(selectCameraVec[i] - 1);

            const char *sendBuf[] = { cmdBuf, "wus\r" };
            ret = computeInterface->InterfaceCmdSend(sendBuf, ARRAY_SIZE(sendBuf));
            if (ret != FW_SUCCESS) {
                FWLOG_ERROR("Set interface camera param failed!");
                errCode = computeInterface->GetCameraResponseErrorCode(selectCameraVec[i]);
                WorkManager::GetInstance()->ProcessCMDResponse(data, errCode);
                retPrint = false;
                continue;
            }

            CameraConfigType_t config;
            int cameraId = 0;
            ret = ConfigManager::ReadCameraConfig(config);
            if (ret != FW_SUCCESS) {
                FWLOG_ERROR("Can't read camera config failed!");
                WorkManager::GetInstance()->ProcessCMDResponse(data, CMD_RESPONSE_CAMERA_CONFIG_VISIT_FAILED);
                retPrint = false;
                continue;
            }

            switch (computeInterface->interfaceId_) {
                case DEVICE_ID_IF1_BOARD: { cameraId = 0 + (selectCameraVec[i] - 1); break; }
                case DEVICE_ID_IF2_BOARD: { cameraId = 3 + (selectCameraVec[i] - 1); break; }
                case DEVICE_ID_IF3_BOARD: { cameraId = 6 + (selectCameraVec[i] - 1); break; }
            }

            config.camera[cameraId].triggerMode = (semMode == 1) ? CAMERA_TRIGGER_EXTERNAL : CAMERA_TRIGGER_INTERNAL;

            ret = ConfigManager::WriteCameraConfig(config);
            if (ret != FW_SUCCESS) {
                FWLOG_ERROR("Can't write camera config failed!");
                WorkManager::GetInstance()->ProcessCMDResponse(data, CMD_RESPONSE_CAMERA_CONFIG_VISIT_FAILED);
                retPrint = false;
                continue;
            }

            FWLOG_INFO("Set interface (%d) camera (%d) sem mode(%d) success!", computeInterface->interfaceId_, selectCameraVec[i], semMode);

        }
    } while (0);
    if (retPrint) {
        WorkManager::GetInstance()->ProcessCMDResponse(data, errCode);
    }
}


/**
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfaceMesWsRawSend(UpperDataProtocolType_t &data, void *userData)
{
    ComputeDeviceInterface *computeInterface = (ComputeDeviceInterface *)userData;
    uint32_t value = 0;

    if (!computeInterface || !computeInterface->pos_data_virtual_addr) return;


    if (data.frame.size() < sizeof(GeosunWsRawNeedDataType_t)) {
#if COMPUTE_DEVICE_INTERFACE_DEBUG_EN
        FWLOG_ERROR("InterfaceMesWsRawSend frame too small: %zu", data.frame.size());
#endif
        return;
    }


    GeosunWsRawNeedDataType_t Wsdata{};
    try {
        std::memcpy(&Wsdata, data.frame.data(), sizeof(Wsdata));
    } catch(...) {
        FWLOG_ERROR("The InterfaceMesWsRawSend data parse failed!");
        return;
    }

#if COMPUTE_DEVICE_INTERFACE_DEBUG_EN
    FWLOG_INFO("InterfaceMesWsRawSend: %d-%d-%d %d:%d:%d", Wsdata.year, Wsdata.mon, Wsdata.day, Wsdata.hour, Wsdata.min, Wsdata.ms);
#endif

    // 写 FPGA 时间寄存器
    value = Wsdata.year;
    memcpy((char *)computeInterface->pos_data_virtual_addr + 0x00, &value, sizeof(uint32_t)); // u2Year
    value = Wsdata.mon;
    memcpy((char *)computeInterface->pos_data_virtual_addr + 0x04, &value, sizeof(uint32_t)); // u1Mon
    value = Wsdata.day;
    memcpy((char *)computeInterface->pos_data_virtual_addr + 0x08, &value, sizeof(uint32_t)); // u1Day
    value = Wsdata.hour;
    memcpy((char *)computeInterface->pos_data_virtual_addr + 0x0C, &value, sizeof(uint32_t)); // u1Hour
    value = Wsdata.min;
    memcpy((char *)computeInterface->pos_data_virtual_addr + 0x10, &value, sizeof(uint32_t)); // u1Min
    value = Wsdata.ms;
    memcpy((char *)computeInterface->pos_data_virtual_addr + 0x14, &value, sizeof(uint32_t)); // u2Ms
}

/**
 * @brief Gnss辅助数据发送回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfaceMesGnssFormatSend(UpperDataProtocolType_t &data, void *userData)
{
    ComputeDeviceInterface *computeInterface = (ComputeDeviceInterface *)userData;


    if (!computeInterface || !computeInterface->pos_data_virtual_addr) return;


    if (data.frame.size() < sizeof(GensunGnssFormatNeedDataType_t)) {
#if COMPUTE_DEVICE_INTERFACE_DEBUG_EN
        FWLOG_ERROR("InterfaceMesGnssFormatSend frame too small: %zu", data.frame.size());
#endif
        return;
    }


    GensunGnssFormatNeedDataType_t Gnssdata{};
    try {
        std::memcpy(&Gnssdata, data.frame.data(), sizeof(Gnssdata));
    } catch(...) {
        FWLOG_ERROR("The InterfaceMesGnssFormatSend data parse failed!");
        return;
    }


#if COMPUTE_DEVICE_INTERFACE_DEBUG_EN
    FWLOG_INFO("InterfaceMesGnssFormatSend:");
    FWLOG_INFO("BLH      [%.6f %.6f %.6f]", Gnssdata.BLH[0], Gnssdata.BLH[1], Gnssdata.BLH[2]);
    FWLOG_INFO("deltaENH [%.6f %.6f %.6f]", Gnssdata.deltaENH[0], Gnssdata.deltaENH[1], Gnssdata.deltaENH[2]);
    FWLOG_INFO("VENH     [%.6f %.6f %.6f]", Gnssdata.VENH[0], Gnssdata.VENH[1], Gnssdata.VENH[2]);
    FWLOG_INFO("deltaVENH[%.6f %.6f %.6f]", Gnssdata.deltaVENH[0], Gnssdata.deltaVENH[1], Gnssdata.deltaVENH[2]);
    FWLOG_INFO("quality  [%d]", Gnssdata.quality);
#endif
    // BLH
    WriteFpgaDouble(Gnssdata.BLH[0], (char *)computeInterface->pos_data_virtual_addr + 0x18);
    WriteFpgaDouble(Gnssdata.BLH[1], (char *)computeInterface->pos_data_virtual_addr + 0x20);
    WriteFpgaDouble(Gnssdata.BLH[2], (char *)computeInterface->pos_data_virtual_addr + 0x28);

    // deltaENH
    WriteFpgaDouble(Gnssdata.deltaENH[0], (char *)computeInterface->pos_data_virtual_addr + 0x30);
    WriteFpgaDouble(Gnssdata.deltaENH[1], (char *)computeInterface->pos_data_virtual_addr + 0x38);
    WriteFpgaDouble(Gnssdata.deltaENH[2], (char *)computeInterface->pos_data_virtual_addr + 0x40);

    // VENH
    WriteFpgaDouble(Gnssdata.VENH[0], (char *)computeInterface->pos_data_virtual_addr + 0x48);
    WriteFpgaDouble(Gnssdata.VENH[1], (char *)computeInterface->pos_data_virtual_addr + 0x50);
    WriteFpgaDouble(Gnssdata.VENH[2], (char *)computeInterface->pos_data_virtual_addr + 0x58);

    // deltaVENH
    WriteFpgaDouble(Gnssdata.deltaVENH[0], (char *)computeInterface->pos_data_virtual_addr + 0x60);
    WriteFpgaDouble(Gnssdata.deltaVENH[1], (char *)computeInterface->pos_data_virtual_addr + 0x68);
    WriteFpgaDouble(Gnssdata.deltaVENH[2], (char *)computeInterface->pos_data_virtual_addr + 0x70);

    // quality
    uint32_t quality = Gnssdata.quality;
    memcpy((char *)computeInterface->pos_data_virtual_addr + 0x78, &quality, sizeof(uint32_t));
}
/**
 * @brief Pos辅助数据发送回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfaceMesPosResSend(UpperDataProtocolType_t &data, void *userData)
{
    ComputeDeviceInterface *computeInterface = (ComputeDeviceInterface *)userData;

    if (!computeInterface || !computeInterface->pos_data_virtual_addr) return;


    if (data.frame.size() < sizeof(GeosunPosResultNeedDataType_t)) {
#if COMPUTE_DEVICE_INTERFACE_DEBUG_EN
        FWLOG_ERROR("InterfaceMesPosResSend frame too small: %zu", data.frame.size());
#endif
        return;
    }


    GeosunPosResultNeedDataType_t Posdata{};
    try {
        std::memcpy(&Posdata, data.frame.data(), sizeof(Posdata));
    } catch(...) {
        FWLOG_ERROR("The InterfaceMesPosResSend data parse failed!");
        return;
    }

#if COMPUTE_DEVICE_INTERFACE_DEBUG_EN
    FWLOG_INFO("InterfaceMesPosResSend:");
    FWLOG_INFO("LLH      [%.6f %.6f %.6f]", Posdata.Longitude, Posdata.Latitude, Posdata.Height);
    FWLOG_INFO("DeltaENH [%.6f %.6f %.6f]", Posdata.DeltaENH[0], Posdata.DeltaENH[1], Posdata.DeltaENH[2]);
    FWLOG_INFO("PRY      [%.6f %.6f %.6f]", Posdata.Pitch, Posdata.Roll, Posdata.Yaw);
#endif

    // Lon/Lat/H
    WriteFpgaDouble(Posdata.Longitude, (char *)computeInterface->pos_data_virtual_addr + 0x7C);
    WriteFpgaDouble(Posdata.Latitude, (char *)computeInterface->pos_data_virtual_addr + 0x84);
    WriteFpgaDouble(Posdata.Height, (char *)computeInterface->pos_data_virtual_addr + 0x8C);

    // 位置标准差
    WriteFpgaDouble(Posdata.DeltaENH[0], (char *)computeInterface->pos_data_virtual_addr + 0x94);
    WriteFpgaDouble(Posdata.DeltaENH[1], (char *)computeInterface->pos_data_virtual_addr + 0x9C);
    WriteFpgaDouble(Posdata.DeltaENH[2], (char *)computeInterface->pos_data_virtual_addr + 0xA4);

    // 姿态角 Pitch/Roll/Yaw
    WriteFpgaDouble(Posdata.Pitch, (char *)computeInterface->pos_data_virtual_addr + 0xAC);
    WriteFpgaDouble(Posdata.Roll, (char *)computeInterface->pos_data_virtual_addr + 0xB4);
    WriteFpgaDouble(Posdata.Yaw, (char *)computeInterface->pos_data_virtual_addr + 0xBC);
}


/**
 * @brief 电源上电回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfacePowerUp(UpperDataProtocolType_t &data, void *userData)
{
#define MASTER_CTRL_FPGA_REG_BASE                  (0xA0010000)     /**< 主控板FPGA寄存器基地址 */
#define WAIT_INTERFACE_RESET_TIMEOUT               (60)             /**< 等待接口板复位超时时间, 单位s */

    FWLOG_INFO("The InterfacePowerUp callback enter!");

    ComputeDeviceInterface *computeInterface = (ComputeDeviceInterface *)userData;
    int ret = FW_SUCCESS;
    int interfaceNum = 0;
    uint32_t offset = 0;

    CMDResponseErrCodeType_e errCode = CMD_RESPONSE_SUCCESS;
    UpperDataProtocolType_t responData = data;

    do {
    
        if (computeInterface->powerUpOrDown == true) {
            FWLOG_ERROR("The interface %02x is up!", computeInterface->interfaceId_);
            errCode = CMD_RESPONSE_INTERFACE_BOARD_REPEAT_UP;
            break;
        }

        switch (computeInterface->interfaceId_) {
            case DEVICE_ID_IF1_BOARD: interfaceNum = 0; break;
            case DEVICE_ID_IF2_BOARD: interfaceNum = 1; break;
            case DEVICE_ID_IF3_BOARD: interfaceNum = 2; break;
            default: interfaceNum = 0; break;
        }

        for (int i = 0 ; i < WAIT_INTERFACE_RESET_TIMEOUT; i++) {
            
            ret = DevmemRead(MASTER_CTRL_FPGA_REG_BASE + ((0x30 + interfaceNum) * 4));
            if (ret != 0) {
                FWLOG_INFO("The interface %02x reset success!", computeInterface->interfaceId_);
                break;
            }
            FWLOG_INFO("Wait interface %02x reset: %d cnt.", computeInterface->interfaceId_, i);
            sleep(1);
        }

        if (ret == 0) {
            FWLOG_ERROR("The interface %02x reset failed!", computeInterface->interfaceId_);
            errCode = CMD_RESPONSE_INTERFACE_BOARD_RESET_ERROR;
            break;
        }

        ret = computeInterface->duartUnique_->Init(COMPUTE_DEV_INTERFACE_BAUD);
        if (ret != 0) {
            FWLOG_ERROR("hardware::Duart Init failed!");
            errCode = CMD_RESPONSE_INTERFACE_BOARD_RESET_ERROR;
            break;
        }

        computeInterface->SetInterfaceFpgaInitReg();
        computeInterface->TryToUpdateCameraConfig();
            
        computeInterface->powerUpOrDown = true; 
        computeInterface->kbParamFileTranEn = true;

        /**< 打印看下当前接口板相机配置信息，方便后续调试 */
        for (int i = 0; i < 3; i++) {
            computeInterface->InterfaceSelectPhoto(i);

            const char *sendBuf[] = { "gcp\r", "wus\r" };
            computeInterface->InterfaceCmdSend(sendBuf, ARRAY_SIZE(sendBuf));
        }


    } while(0);

   
    switch (computeInterface->interfaceId_) {
        case DEVICE_ID_IF1_BOARD: responData.devId = DEVICE_ID_IF1_BOARD; responData.cmdId = CTRL_CMD_POWER_INTERFACE_1; break;
        case DEVICE_ID_IF2_BOARD: responData.devId = DEVICE_ID_IF2_BOARD; responData.cmdId = CTRL_CMD_POWER_INTERFACE_2; break;
        case DEVICE_ID_IF3_BOARD: responData.devId = DEVICE_ID_IF3_BOARD; responData.cmdId = CTRL_CMD_POWER_INTERFACE_3; break;
    }
    WorkManager::GetInstance()->ProcessCMDResponse(responData, errCode);

#undef  MASTER_CTRL_FPGA_REG_BASE
}

/**
 * @brief 电源下电回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfacePowerDown(UpperDataProtocolType_t &data, void *userData)
{
    FWLOG_INFO("The InterfacePowerDown callback enter!");

    ComputeDeviceInterface *computeInterface = (ComputeDeviceInterface *)userData;

    UpperDataProtocolType_t responData = data;

    switch (computeInterface->interfaceId_) {
        case DEVICE_ID_IF1_BOARD: responData.devId = DEVICE_ID_IF1_BOARD; responData.cmdId = CTRL_CMD_POWER_INTERFACE_1; break;
        case DEVICE_ID_IF2_BOARD: responData.devId = DEVICE_ID_IF2_BOARD; responData.cmdId = CTRL_CMD_POWER_INTERFACE_2; break;
        case DEVICE_ID_IF3_BOARD: responData.devId = DEVICE_ID_IF3_BOARD; responData.cmdId = CTRL_CMD_POWER_INTERFACE_3; break;
    }
    WorkManager::GetInstance()->ProcessCMDResponse(responData, CMD_RESPONSE_SUCCESS);

    computeInterface->powerUpOrDown = false; 
    computeInterface->kbParamFileTranEn = false;
}



/**
 * @brief 发送KB参数文件到指定地址
 * @param [in] kbFile: KB文件路径
 * @param [in] dst: 目标地址
 * @return true:成功 false:失败
 */
bool ComputeDeviceInterface::SendKBcalib(const std::string &kbFile, uint64_t dstPhyAddr)
{
    constexpr size_t KB_CALIB_CHUNK_SIZE = 10 * 1024 * 1024; // 10MB，4字节对齐

    FILE *fp = nullptr;
    bool ret = true;
    struct stat st = {};

    do {
        fp = fopen(kbFile.c_str(), "rb");
        if (!fp) {
            FWLOG_ERROR("Can't fopen %s file!", kbFile.c_str());
            ret = false;
            break;
        }

        if (stat(kbFile.c_str(), &st) != 0) {
            FWLOG_ERROR("Can't get %s file stat!", kbFile.c_str());
            ret = false;
            break;
        }

        if (KB_CALIB_FILE_SIZE != st.st_size) {
            FWLOG_WARN("Kb file size is not match, file(%d) dest(%d)", st.st_size, KB_CALIB_FILE_SIZE);
        }

        std::vector<char> chunkBuf(KB_CALIB_CHUNK_SIZE);
        size_t totalWrite = 0;

        while (totalWrite < static_cast<size_t>(st.st_size)) {
            const size_t remain = static_cast<size_t>(st.st_size) - totalWrite;
            const size_t needRead = std::min(remain, KB_CALIB_CHUNK_SIZE);

            size_t n = std::fread(chunkBuf.data(), 1, needRead, fp);
            if (n != needRead) {
                FWLOG_ERROR("Read size not match, read size(%zu) expect(%zu)", n, needRead);
                ret = false;
                break;
            }

            if (n % 4 != 0) {
                FWLOG_ERROR("Chunk size (%zu) is not 4-byte aligned!", n);
                ret = false;
                break;
            }

            for (size_t i = 0; i < n; i += 4) {
                uint8_t temp = chunkBuf[i];
                chunkBuf[i] = chunkBuf[i+3];
                chunkBuf[i+3] = temp;

                temp = chunkBuf[i+1];
                chunkBuf[i+1] = chunkBuf[i+2];
                chunkBuf[i+2] = temp;
            }

            void *mapAddr = hardware::MapAddrPhy2Vir(dstPhyAddr + totalWrite, n);
            if (!mapAddr) {
                FWLOG_ERROR("MapAddrPhy2Vir failed, phy addr: 0x%lx size:%zu", dstPhyAddr + totalWrite, n);
                ret = false;
                break;
            }

            memcpy(mapAddr, chunkBuf.data(), n);
            hardware::UnMapAddrPhy2Vir(mapAddr, n);
            totalWrite += n;
        }

        if (!ret) {
            break;
        }

        if (totalWrite != static_cast<size_t>(st.st_size)) {
            FWLOG_WARN("SendKBcalib write size mismatch, write(%zu) file(%zu)", totalWrite, static_cast<size_t>(st.st_size));
        }

    } while (0);

    if (fp) {
        fclose(fp);
    }

    return ret;
}



/**
 * @brief 设置接口板FPGA初始化寄存器
 */
void ComputeDeviceInterface::SetInterfaceFpgaInitReg(void)
{
    std::string xmlPath = "";
    std::string xmlFileName = "";
    int regCnt = 0;

    switch (interfaceId_) {
        case DEVICE_ID_IF1_BOARD: xmlFileName = INTERFACE_BOARD_1_XML_PATH; break;
        case DEVICE_ID_IF2_BOARD: xmlFileName = INTERFACE_BOARD_2_XML_PATH; break;
        case DEVICE_ID_IF3_BOARD: xmlFileName = INTERFACE_BOARD_3_XML_PATH; break;
        default:                  xmlFileName = INTERFACE_BOARD_1_XML_PATH; break;
    }

    xmlPath = FIRMEWARE_APP_HOME_PATH + std::string("/") + xmlFileName;
    
    for(int ch = 0; ch < 11; ch++)
    {
        std::string path = "/system/InitConfig/mod_seq/reg_seq_" + std::to_string(ch);
        regCnt += GetRegistersInPath(xmlPath, path);
    }

    FWLOG_INFO("InitConfig Success regCnt = %d",regCnt);
}


/**
 * @brief 设置接口板FPGA 启动传输寄存器
 */
void ComputeDeviceInterface::SetInterfaceFpgaStartReg(void)
{
    std::string xmlPath = "";
    std::string xmlFileName = "";
    int regCnt = 0;

    switch (interfaceId_) {
        case DEVICE_ID_IF1_BOARD: xmlFileName = INTERFACE_BOARD_1_XML_PATH; break;
        case DEVICE_ID_IF2_BOARD: xmlFileName = INTERFACE_BOARD_2_XML_PATH; break;
        case DEVICE_ID_IF3_BOARD: xmlFileName = INTERFACE_BOARD_3_XML_PATH; break;
        default:                  xmlFileName = INTERFACE_BOARD_1_XML_PATH; break;
    }

    xmlPath = FIRMEWARE_APP_HOME_PATH + std::string("/") + xmlFileName;
    

    std::string path = "/system/StartSystem/reg_seq_0";
    regCnt += GetRegistersInPath(xmlPath, path);


    FWLOG_INFO("StartSystem Success regCnt = %d",regCnt);
}

/**
 * @brief 设置接口板FPGA 停止传输寄存器
 */
void ComputeDeviceInterface::SetInterfaceFpgaStopReg(void)
{
    std::string xmlPath = "";
    std::string xmlFileName = "";
    int regCnt = 0;

    switch (interfaceId_) {
        case DEVICE_ID_IF1_BOARD: xmlFileName = INTERFACE_BOARD_1_XML_PATH; break;
        case DEVICE_ID_IF2_BOARD: xmlFileName = INTERFACE_BOARD_2_XML_PATH; break;
        case DEVICE_ID_IF3_BOARD: xmlFileName = INTERFACE_BOARD_3_XML_PATH; break;
        default:                  xmlFileName = INTERFACE_BOARD_1_XML_PATH; break;
    }

    xmlPath = FIRMEWARE_APP_HOME_PATH + std::string("/") + xmlFileName;
    

    std::string path = "/system/StopSystem/reg_seq_0";
    regCnt += GetRegistersInPath(xmlPath, path);


    FWLOG_INFO("StopSystem Success regCnt = %d",regCnt);
}





int ComputeDeviceInterface::GetRegistersInPath(const std::string xmlPath, const std::string& base_path)
{
    HardwareXml x_hw(xmlPath.c_str());

    FWLOG_INFO("Get xml path: %s", base_path.c_str());

    int sent_count = 0;
    int ret = 0, num = 100;
    ret |= x_hw.GetAttributeByInt(base_path.data(), "num", &num);

    FWLOG_INFO("Get num: %d", num);
    if (ret != 0) {
        FWLOG_ERROR("base_path: %s not find", base_path.c_str());
        return -1;
    }

    num = num > 100 ? 100 : num;
    for (int reg_idx = 1; reg_idx <= num; reg_idx++) {  // 假设最多100个寄存器
        std::string path = base_path + "/reg_" + std::to_string(reg_idx);
        
        uint64_t addr = 0;
        int val = 0;
        int delay = 0;
        std::string name;
        
        ret = 0;
        ret |= x_hw.GetAttributeByString(path.data(), "name", &name);
        ret |= x_hw.GetAttributeByInt(path.data(), "delay", &delay);

        ret |= x_hw.GetAttributeByInt64(path.data(), "addr", &addr);
        ret |= x_hw.GetAttributeByInt(path.data(), "val", &val);

        DevmemWrite(addr, val);

        if (ret != 0) {
            // 这个索引不存在，停止遍历
            if (reg_idx > 1) break;  // 至少找到了1个寄存器
            // log("reg %d not find\r\n", reg_idx);
            continue;
        }
        
 
        FWLOG_INFO("  [%2d] %-25s: 0x%lx = 0x%x", reg_idx, name.c_str(), addr, val);
        if (delay > 0) {
            FWLOG_INFO(" (delay=%dms)", delay);
            usleep(delay * 1000);
        }
        
        sent_count++;
    }
    
    // 如果数字索引没找到，尝试获取子节点列表
    if (sent_count == 0) {
        std::list<std::string> reg_nodes;
        if (x_hw.GetChildList((char*)base_path.c_str(), &reg_nodes) == 0) {
            for (const auto& node : reg_nodes) {
                std::string path = base_path + "/" + node;
                
                unsigned long addr = 0;
                int val = 0;
                int delay = 0;
                std::string name;
                
                int ret = 0;
                ret |= x_hw.GetAttributeByString(path.data(), "name", &name);
                ret |= x_hw.GetAttributeByInt(path.data(), "delay", &delay);

                ret |= x_hw.GetAttributeByInt64(path.data(), "addr", &addr);
                ret |= x_hw.GetAttributeByInt(path.data(), "val", &val);

                DevmemWrite(addr, val);
                
                if (ret == 0) {
                    // write_register(addr, val);
                    FWLOG_INFO("  %-25s: 0x%lx = 0x%x", name.c_str(), addr, val);
                    if (delay > 0) {
                        FWLOG_INFO(" (delay=%dms)", delay);
                        usleep(delay * 1000);
                    }
                    
                    sent_count++;
                }
            }
        }
    }
    
    FWLOG_INFO("Send Total %d regusters", sent_count);
    return sent_count;
}


/**
 * @brief 尝试从相机内获取更新配置信息，在相机上电时尝试更新配置信息
 */
void ComputeDeviceInterface::TryToUpdateCameraConfig(void)
{
    int ret = FW_SUCCESS;

    CameraConfigType_t config;

    int cameraTriggerMode = 0;
    int cameraExpTime     = 0;
    int cameraWorkMode    = 0;

    do {

        ret = ConfigManager::ReadCameraConfig(config);
        if (ret != FW_SUCCESS) {
            FWLOG_ERROR("Can't read camera config failed!");
            break;
        }

        switch (interfaceId_) {
            case DEVICE_ID_IF1_BOARD: {
                for (size_t i = 0; i < 3; i++) {
                    InterfaceSelectPhoto(i);

                    ret = InterfaceCmdSendGetTriggerMode(cameraTriggerMode);
                    if (ret == FW_SUCCESS) {
                        config.camera[0 + i].triggerMode = (CameraTriggerModeType_e)cameraTriggerMode;
                    }

                    ret = InterfaceCmdSendGetExpTime(cameraExpTime);
                    if (ret == FW_SUCCESS) {
                        config.camera[0 + i].expTime = cameraExpTime;
                    }

                    ret = InterfaceCmdSendGetWorkMode(cameraWorkMode);
                    if (ret == FW_SUCCESS) {
                        config.camera[0 + i].workMode = (CameraPhotoWorkModeType_e)cameraWorkMode;
                    }
                }

                break;
            }

            case DEVICE_ID_IF2_BOARD: {
                for (size_t i = 0; i < 3; i++) {
                    InterfaceSelectPhoto(i);

                    ret = InterfaceCmdSendGetTriggerMode(cameraTriggerMode);
                    if (ret == FW_SUCCESS) {
                        config.camera[3 + i].triggerMode = (CameraTriggerModeType_e)cameraTriggerMode;
                    }

                    ret = InterfaceCmdSendGetExpTime(cameraExpTime);
                    if (ret == FW_SUCCESS) {
                        config.camera[3 + i].expTime = cameraExpTime;
                    }

                    ret = InterfaceCmdSendGetWorkMode(cameraWorkMode);
                    if (ret == FW_SUCCESS) {
                        config.camera[3 + i].workMode = (CameraPhotoWorkModeType_e)cameraWorkMode;
                    }
                }

                break;
            }

            case DEVICE_ID_IF3_BOARD: {

                for (size_t i = 0; i < 2; i++) {
                    InterfaceSelectPhoto(i);

                    ret = InterfaceCmdSendGetTriggerMode(cameraTriggerMode);
                    if (ret == FW_SUCCESS) {
                        config.camera[6 + i].triggerMode = (CameraTriggerModeType_e)cameraTriggerMode;
                    }

                    ret = InterfaceCmdSendGetExpTime(cameraExpTime);
                    if (ret == FW_SUCCESS) {
                        config.camera[6 + i].expTime = cameraExpTime;
                    }

                    ret = InterfaceCmdSendGetWorkMode(cameraWorkMode);
                    if (ret == FW_SUCCESS) {
                        config.camera[6 + i].workMode = (CameraPhotoWorkModeType_e)cameraWorkMode;
                    }
                }

                break;
            }
        }

        ret = ConfigManager::WriteCameraConfig(config);
        if (ret != FW_SUCCESS) {
            FWLOG_ERROR("Can't write camera config failed!");
            break;
        }

    } while (0);
}   



/**
 * @brief 设置接口板FPGA 图像宽度寄存器
 * @param [in] mode: 图像模式
 */
void ComputeDeviceInterface::SetInterfaceFpgaImageWHReg(InterfaceImageModeType_t mode)
{
    int value = 0;

    /**
     * @note 读取下TDI输出选择寄存器，该寄存器决定输出TDI原图还是处理后的图
     */
    int tdi_select = 0;
    memcpy(&tdi_select, (char *)system_ctrl_virtual_addr + 0x100, sizeof(uint32_t));

    switch (mode) {
        case INTERFACE_IMAGE_MATRIX_MODE: {

            value = 3000 / 8;
            memcpy((char *)system_ctrl_virtual_addr + 0x8C, &value, sizeof(uint32_t));
            value = 1250 + 1;
            memcpy((char *)system_ctrl_virtual_addr + 0x90, &value, sizeof(uint32_t));
            value = 24000 / 8;
            memcpy((char *)system_ctrl_virtual_addr + 0x94, &value, sizeof(uint32_t));
            value = 5000 + 1;
            memcpy((char *)system_ctrl_virtual_addr + 0x98, &value, sizeof(uint32_t));
            value = 15000 / 8;
            memcpy((char *)system_ctrl_virtual_addr + 0x9C, &value, sizeof(uint32_t));
            value = 5000 + 1;
            memcpy((char *)system_ctrl_virtual_addr + 0xA0, &value, sizeof(uint32_t));
            value = 24000 / 8;
            memcpy((char *)system_ctrl_virtual_addr + 0xA4, &value, sizeof(uint32_t));
            value = 5000 + 1;
            memcpy((char *)system_ctrl_virtual_addr + 0xA8, &value, sizeof(uint32_t));

            break;
        }

        case INTERFACE_IMAGE_TDI_35_MODE: {

            //value = (tdi_select == 1) ? (24000 / 8) : (12000 / 8);
            value=(24000 / 8);
            memcpy((char *)system_ctrl_virtual_addr + 0x8C, &value, sizeof(uint32_t));
            //value = (tdi_select == 1) ? (5000 + 8) : (35 + 1);
            value=(5000 + 1);
            memcpy((char *)system_ctrl_virtual_addr + 0x90, &value, sizeof(uint32_t));
            value = 24000 / 8;
            memcpy((char *)system_ctrl_virtual_addr + 0x94, &value, sizeof(uint32_t));
            value = 5000 + 1;
            memcpy((char *)system_ctrl_virtual_addr + 0x98, &value, sizeof(uint32_t));
            value = 15000 / 8;
            memcpy((char *)system_ctrl_virtual_addr + 0x9C, &value, sizeof(uint32_t));
            //value = 35 + 1;
            value = 5000 + 1;
            memcpy((char *)system_ctrl_virtual_addr + 0xA0, &value, sizeof(uint32_t));
            value = 24000 / 8;
            memcpy((char *)system_ctrl_virtual_addr + 0xA4, &value, sizeof(uint32_t));
            value = 5000 + 1;
            memcpy((char *)system_ctrl_virtual_addr + 0xA8, &value, sizeof(uint32_t));

            value = 35;
            memcpy((char *)system_ctrl_virtual_addr + 0xB0, &value, sizeof(uint32_t));
            break;
        }

        case INTERFACE_IMAGE_TDI_64_MODE: {

            //value = (tdi_select == 1) ? (24000 / 8) : (12000 / 8);
            value=(24000 / 8);
            memcpy((char *)system_ctrl_virtual_addr + 0x8C, &value, sizeof(uint32_t));
            //value = (tdi_select == 1) ? (5000 / 8) : (64 + 1);
            value=(5000 + 1);
            memcpy((char *)system_ctrl_virtual_addr + 0x90, &value, sizeof(uint32_t));
            value = 24000 / 8;
            memcpy((char *)system_ctrl_virtual_addr + 0x94, &value, sizeof(uint32_t));
            value = 5000 + 1;
            memcpy((char *)system_ctrl_virtual_addr + 0x98, &value, sizeof(uint32_t));
            value = 15000 / 8;
            memcpy((char *)system_ctrl_virtual_addr + 0x9C, &value, sizeof(uint32_t));
            //value = 64 + 1;
            value=(5000 + 1);
            memcpy((char *)system_ctrl_virtual_addr + 0xA0, &value, sizeof(uint32_t));
            value = 24000 / 8;
            memcpy((char *)system_ctrl_virtual_addr + 0xA4, &value, sizeof(uint32_t));
            value = 5000 + 1;
            memcpy((char *)system_ctrl_virtual_addr + 0xA8, &value, sizeof(uint32_t));

            value = 64;
            memcpy((char *)system_ctrl_virtual_addr + 0xB0, &value, sizeof(uint32_t));
            break;
        }

        default: {
            break;
        }
    }
}


/**
 * @brief 获取命令回复相机错误码
 * @param [in] boardCamId: 板载相机ID(1 2 3)
 * @return CMDResponseErrCodeType_e 命令返回错误码枚举
 */
CMDResponseErrCodeType_e ComputeDeviceInterface::GetCameraResponseErrorCode(int boardCamId)
{
    int camError = CMD_RESPONSE_CAMERA_1_COMM_ERROR;

    switch (this->interfaceId_) {
        case DEVICE_ID_IF1_BOARD: camError += (boardCamId - 1 + 0); break;
        case DEVICE_ID_IF2_BOARD: camError += (boardCamId - 1 + 3); break;
        case DEVICE_ID_IF3_BOARD: camError += (boardCamId - 1 + 6); break;
        default: camError = CMD_RESPONSE_CAMERA_COMM_ERROR;         break;
    }

    return (CMDResponseErrCodeType_e)camError;
}






