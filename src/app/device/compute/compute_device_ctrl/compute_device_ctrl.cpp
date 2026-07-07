/**
 * @file    compute_device_ctrl.cpp
 * @brief   主控板设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#include "compute_device_ctrl.hpp"
#include "sensor_device_geosun.hpp"
#include "duart.h"
#include "h_fpga.h"
#include "thread.hpp"
#include "util.h"
#include "config_manager.hpp"
#include "work_manager.hpp"
#include "x_hardware.h"
#include "misc_tools.hpp"

#include <thread>
#include <chrono>
#include <fstream>
#include <sys/mman.h>   
#include <unistd.h>     
#include <fcntl.h>      
#include <errno.h> 


/**
 * @brief 构造函数
 */
ComputeDeviceCtrl::ComputeDeviceCtrl() : MasterCtrlThread_(nullptr),
                                        MasterCtrlThreadQuite_(true),
                                        MasterCtrlPosThread_(nullptr),
                                        MasterCtrlPosThreadQuite_(true),
                                        MasterCtrlDma0RecvThread_(nullptr),
                                        MasterCtrlDma0RecvThreadQuite_(true),
                                        MasterCtrlDma1RecvThread_(nullptr),
                                        MasterCtrlDma1RecvThreadQuite_(true),
                                        MasterCtrlDma2RecvThread_(nullptr),
                                        MasterCtrlDma2RecvThreadQuite_(true)                                  
{
    manufacturer = "ZMVision Technology";
    model = "Master Ctrl Board";
    version = "";
    sn = "";
    status = DEVICE_STATUS_UNKNOW;
    
    compressDownEn_ = false;
    compressDownStatus = MASTER_CTRL_CD_STATUS_IDLE;

    telemetryData = {0};

    dataQueue_ = std::make_unique<BlockQueue<UpperDataProtocolType_t>>(MASTER_CTRL_PRO_DATA_QUEUE_SIZE);
    if (!dataQueue_) {
        FWLOG_ERROR("dataQueue_ make failed!");
    }

    posQueue_ = std::make_unique<BlockQueue<UpperDataProtocolType_t>>(MASTER_CTRL_PRO_POS_DATA_QUEUE_SIZE);
    if (!posQueue_) {
        FWLOG_ERROR("posQueue_ make failed!");
    }


    /* -------- DMA0 ------- */
    masterCtrlDma0_.dmaHandle = std::make_unique<hardware::Sgdma>(0, hardware::Sgdma::S2MM);
    if (!masterCtrlDma0_.dmaHandle) {
        FWLOG_ERROR("dma0 dmaHandle make failed!");
    }

    masterCtrlDma0_.ps_phyaddr = MASTER_CTRL_DMA_BASE + MASTER_CTRL_DMA0_BUF_ADDR;
    masterCtrlDma0_.ddr_size   = MASTER_CTRL_DMA0_BUF_SIZE;
    masterCtrlDma0_.unit_size  = MASTER_CTRL_DMA_UNIT_SIZE;

    masterCtrlDma0_.recvRingBuf = std::make_unique<mode::FpgaBuf>((int *)masterCtrlDma0_.ps_phyaddr, (long long)masterCtrlDma0_.ddr_size, masterCtrlDma0_.unit_size);
    if (!masterCtrlDma0_.recvRingBuf) {
        FWLOG_ERROR("dma0 recvRingBuf make failed!");
    }

    masterCtrlDma0_.virtual_addr = hardware::MapAddrPhy2Vir(masterCtrlDma0_.ps_phyaddr, masterCtrlDma0_.ddr_size);

    /* -------- DMA1 ------- */
    masterCtrlDma1_.dmaHandle = std::make_unique<hardware::Sgdma>(1, hardware::Sgdma::S2MM);
    if (!masterCtrlDma1_.dmaHandle) {
        FWLOG_ERROR("dma1 dmaHandle make failed!");
    }

    masterCtrlDma1_.ps_phyaddr = MASTER_CTRL_DMA_BASE + MASTER_CTRL_DMA1_BUF_ADDR;
    masterCtrlDma1_.ddr_size   = MASTER_CTRL_DMA1_BUF_SIZE;
    masterCtrlDma1_.unit_size  = MASTER_CTRL_DMA_UNIT_SIZE;

    masterCtrlDma1_.recvRingBuf = std::make_unique<mode::FpgaBuf>((int *)masterCtrlDma1_.ps_phyaddr, (long long)masterCtrlDma1_.ddr_size, masterCtrlDma1_.unit_size);
    if (!masterCtrlDma1_.recvRingBuf) {
        FWLOG_ERROR("dma1 recvRingBuf make failed!");
    }

    masterCtrlDma1_.virtual_addr = hardware::MapAddrPhy2Vir(masterCtrlDma1_.ps_phyaddr, masterCtrlDma1_.ddr_size);

    /* -------- DMA2 ------- */
    masterCtrlDma2_.dmaHandle = std::make_unique<hardware::Sgdma>(2, hardware::Sgdma::S2MM);
    if (!masterCtrlDma2_.dmaHandle) {
        FWLOG_ERROR("dma2 dmaHandle make failed!");
    }

    masterCtrlDma2_.ps_phyaddr = MASTER_CTRL_DMA_BASE + MASTER_CTRL_DMA2_BUF_ADDR;
    masterCtrlDma2_.ddr_size   = MASTER_CTRL_DMA2_BUF_SIZE;
    masterCtrlDma2_.unit_size  = MASTER_CTRL_DMA_UNIT_SIZE;

    masterCtrlDma2_.recvRingBuf = std::make_unique<mode::FpgaBuf>((int *)masterCtrlDma2_.ps_phyaddr, (long long)masterCtrlDma2_.ddr_size, masterCtrlDma2_.unit_size);
    if (!masterCtrlDma2_.recvRingBuf) {
        FWLOG_ERROR("dma2 recvRingBuf make failed!");
    }

    masterCtrlDma2_.virtual_addr = hardware::MapAddrPhy2Vir(masterCtrlDma2_.ps_phyaddr, masterCtrlDma2_.ddr_size);

}

/**
 * @brief 析构函数
 */
ComputeDeviceCtrl::~ComputeDeviceCtrl()
{
    manufacturer.clear();
    model.clear();
    version.clear();
    sn.clear();
    status = DEVICE_STATUS_UNKNOW;

    if (masterCtrlDma0_.virtual_addr) {
        hardware::UnMapAddrPhy2Vir(masterCtrlDma0_.virtual_addr, masterCtrlDma0_.ddr_size);
    }

    if (masterCtrlDma1_.virtual_addr) {
        hardware::UnMapAddrPhy2Vir(masterCtrlDma1_.virtual_addr, masterCtrlDma1_.ddr_size);
    }

    if (masterCtrlDma2_.virtual_addr) {
        hardware::UnMapAddrPhy2Vir(masterCtrlDma2_.virtual_addr, masterCtrlDma2_.ddr_size);
    }
    
}

/**
 * @brief Open()
 */
int ComputeDeviceCtrl::Open()
{
    int ret = FW_SUCCESS;

    do {

        /* 初始化回调函数表 */
        masterCtrlMap_ = {
            { CTRL_CMD_POWER_CAMERA,        &ComputeDeviceCtrl::MasterCtrlPower },
            { CTRL_CMD_POWER_INTERFACE_1,   &ComputeDeviceCtrl::MasterCtrlPower },
            { CTRL_CMD_POWER_INTERFACE_2,   &ComputeDeviceCtrl::MasterCtrlPower },
            { CTRL_CMD_POWER_INTERFACE_3,   &ComputeDeviceCtrl::MasterCtrlPower },
            { CTRL_CMD_POWER_SAVE,          &ComputeDeviceCtrl::MasterCtrlPower },
            { CTRL_CMD_POWER_AI,            &ComputeDeviceCtrl::MasterCtrlPower },
            { CTRL_CMD_FAN_SPEED,           &ComputeDeviceCtrl::MasterCtrlFanSpeed },
            
            { CTRL_CMD_COMPRESS_DOWN,       &ComputeDeviceCtrl::MasterCtrlCompressDown },
            
            { CTRL_CMD_SET_CAMERA_EXP,        &ComputeDeviceCtrl::MasterCtrlSetCameraExp },
            { CTRL_CMD_SET_CAMERA_DEBUG_MODE, &ComputeDeviceCtrl::MasterCtrlSetCameraDebugMode },
            { CTRL_CMD_SET_CAMERA_SEM_MODE,   &ComputeDeviceCtrl::MasterCtrlSetCameraSemMode },

            { CTRL_CMD_TELEMETRY,           &ComputeDeviceCtrl::MasterCtrlGetTelemetry },
            { CTRL_CMD_TELEMETRY_CAMERA,    &ComputeDeviceCtrl::MasterCtrlGetTelemetryCamera },

            { CTRL_CMD_INTERNAL_SAVE_TEMPERATURE_ABNORMAL, &ComputeDeviceCtrl::MasterCtrlSaveTemperatureAbnormal },

            { CTRL_CMD_EXT_TRIGGER_CYCLE_SELECT,  &ComputeDeviceCtrl::MasterCtrlExtTriggerCycleSelect },
            { CTRL_CMD_EXT_TRIGGER_SET_PARAM,     &ComputeDeviceCtrl::MasterCtrlExtTriggerCycleSetParam },
            { CTRL_CMD_EXT_TRIGGER_START,         &ComputeDeviceCtrl::MasterCtrlExtTriggerStart }
        };

        masterCtrlPosMap_ = {
            { CTRL_CMD_INTERNAL_MES_GNSS_FORMAT_SEND,      &ComputeDeviceCtrl::MasterCtrlPosGnssSend }
        };


        MasterCtrlThread_ = new std::thread(std::bind(&ComputeDeviceCtrl::MasterCtrlThread, this));
        if (!MasterCtrlThread_) {
            FWLOG_ERROR("Thread MasterCtrlThread create failed!");
            ret = FW_ERROR;
            break;
        } else {
            MasterCtrlThreadQuite_ = false;
        }

        MasterCtrlPosThread_ = new std::thread(std::bind(&ComputeDeviceCtrl::MasterCtrlPosThread, this));
        if (!MasterCtrlPosThread_) {
            FWLOG_ERROR("Thread MasterCtrlPosThread create failed!");
            ret = FW_ERROR;
            break;
        } else {
            MasterCtrlPosThreadQuite_ = false;
        }


        SetDmaInitFpgaReg();

        SetExtTriggerResetFpgaReg();

        SetPowerAdcSpiResetFpgaReg();

        ret = MasterCtrlGpioInit();
        if (ret != FW_SUCCESS) {
            FWLOG_ERROR("MasterCtrl gpio init failed!");
            ret = FW_ERROR;
            break;
        }

        // 上电默认50%转速
        ret = MasterCtrlFanCtrl(MASTER_CTRL_FAN_SPEED_LEVEL_50);
        if (ret != FW_SUCCESS) {
            FWLOG_ERROR("MasterCtrl fan speed %d failed!", MASTER_CTRL_FAN_SPEED_LEVEL_50);
            ret = FW_ERROR;
            break;
        }
        telemetryData.fan_speed = MASTER_CTRL_FAN_SPEED_LEVEL_50;


        FWLOG_INFO("Start init compute device Master Ctrl Resources success.");     

        status = DEVICE_STATUS_NORMAL;

    } while (0);

    return ret;
}


/**
 * @brief Close()
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceCtrl::Close()
{
    MasterCtrlThreadQuite_ = true;
    MasterCtrlPosThreadQuite_ = true;
    MasterCtrlDma0RecvThreadQuite_ = true;
    MasterCtrlDma1RecvThreadQuite_ = true;
    MasterCtrlDma2RecvThreadQuite_ = true;
    DestoryThread(MasterCtrlThread_);
    DestoryThread(MasterCtrlPosThread_);
    DestoryThread(MasterCtrlDma0RecvThread_);
    DestoryThread(MasterCtrlDma1RecvThread_);
    DestoryThread(MasterCtrlDma2RecvThread_);

    FWLOG_INFO("Start release compute device Master Ctrl Resources.");
    return 0;
}

/**
 * @brief Read()
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceCtrl::Read(void *buf, size_t len, int timeout)
{
    FWLOG_WARN("No support Read");
    return 0;
}

/**
 * @brief Write()
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceCtrl::Write(void *buf, size_t len, int timeout)
{
    FWLOG_WARN("No support Write");
    return 0;
}

/**
 * @brief Ctrl()
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceCtrl::Ctrl(uint8_t cmd, void *argv, int len)
{
    FWLOG_WARN("No support Ctrl");
    return 0;
}


/**
 * @brief 写入协议数据
 * @param [in] data: 协议数据
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceCtrl::SetProtocolData(UpperDataProtocolType_t &data)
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
int ComputeDeviceCtrl::SetProtocolDataPos(UpperDataProtocolType_t &data)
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
 * @brief 主控板线程
 */
void ComputeDeviceCtrl::MasterCtrlThread(void)
{
    bool res = false;
    UpperDataProtocolType_t protocolData = {0};


    while (!MasterCtrlThreadQuite_) {   

        /* 等待投递数据 */
        res = dataQueue_->wait_for(protocolData, 200);
        if (!res) {
            continue;
        }

        /* 根据命令ID执行对应回调函数 */
        auto it = masterCtrlMap_.find((MasterCtrlCMDIdType_e)protocolData.cmdId);
        if(it != masterCtrlMap_.end()){
            MasterCtrlCallback function = it->second;
            if(function != NULL){

#if COMPUTE_DEVICE_CTRL_DEBUG_EN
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
 * @brief 主控板POS数据线程
 */
void ComputeDeviceCtrl::MasterCtrlPosThread(void)
{
    bool res = false;
    UpperDataProtocolType_t protocolData = {0};

    while (!MasterCtrlPosThreadQuite_) {   

        /* 等待投递数据 */
        res = posQueue_->wait_for(protocolData, 200);
        if (!res) {
            continue;
        }

        /* 根据命令ID执行对应回调函数 */
        auto it = masterCtrlPosMap_.find((MasterCtrlPosDataIdType_e)protocolData.cmdId);
        if(it != masterCtrlPosMap_.end()){
            MasterCtrlCallback function = it->second;
            if(function != NULL){

#if COMPUTE_DEVICE_CTRL_DEBUG_EN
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
 * @brief 主控板DMA0接收线程
 */
void ComputeDeviceCtrl::MasterCtrlDma0RecvThread(void)
{   
    FWLOG_INFO("MasterCtrlDma0RecvThread Enter!");
    int ret = 0;
    int inc = 0;
    dma_info_packet info;
    int recvCount = 0;

    UpperDataProtocolType_t protocolData = {};

    ret = masterCtrlDma0_.dmaHandle->Init();
    if (ret < 0) {
        FWLOG_ERROR("MasterCtrlDma0RecvThread DMA init failed");
        MasterCtrlDma0RecvThreadQuite_ = true;
        return ;
    } else {
        FWLOG_INFO("Dma0 init is ok!");
    }

    masterCtrlDma0_.recvRingBuf->Reset();
    masterCtrlDma0_.dmaHandle->NewDmaInfo(&info, 0);
    int * productor_addr = masterCtrlDma0_.recvRingBuf->GetProductorAddr();

    masterCtrlDma0_.dmaHandle->InsertEntry(&info, productor_addr, masterCtrlDma0_.recvRingBuf->GetUnitSize());
    info.entry_num = masterCtrlDma0_.recvRingBuf->GetCapacity();

    int last_dma_count = masterCtrlDma0_.dmaHandle->GetRecvCount();

    masterCtrlDma0_.dmaHandle->SendDmaInfo(&info);


    while (!MasterCtrlDma0RecvThreadQuite_)
    {
        ret = masterCtrlDma0_.dmaHandle->SelectBlock();
        if (ret <= 0) {
            continue;
        }

        inc = masterCtrlDma0_.dmaHandle->GetRecvCount() - last_dma_count;
        last_dma_count = masterCtrlDma0_.dmaHandle->GetRecvCount();

#if COMPUTE_DEVICE_CTRL_DEBUG_EN
        FWLOG_INFO("## Get %d block dma0 data ##", inc);
#endif

        for(int i = 0; i < inc; i++) { 
            uint8_t* base = reinterpret_cast<uint8_t*>(masterCtrlDma0_.virtual_addr);
            size_t off_bytes = (size_t)masterCtrlDma0_.recvRingBuf->GetStartAddr();
            int bytes_to_copy = masterCtrlDma0_.recvRingBuf->GetUnitSize();
            static long long total = 0;

            if (compressDownEn_.load()) {
                /* 数据发送到 WorkManager */
                protocolData.devId = DEVICE_ID_UPPER_DMA_DATA;
                protocolData.dmaData.dmaDataAddr = (char *)(base + off_bytes);
                protocolData.dmaData.dmaDataLen = bytes_to_copy;
                WorkManager::GetInstance()->SetProtocolData(protocolData, WORK_MANAGER_TYPE_DATA);
            }
            
            total += bytes_to_copy;

            masterCtrlDma0_.recvRingBuf->ProductorInc(1);
        }

    }

    masterCtrlDma0_.dmaHandle->StopDma();

    masterCtrlDma0_.dmaHandle->DeInit();
    FWLOG_INFO("MasterCtrlDma0RecvThread Exit!");
}



/**
 * @brief 主控板DMA1接收线程
 */
void ComputeDeviceCtrl::MasterCtrlDma1RecvThread(void)
{   
    FWLOG_INFO("MasterCtrlDma1RecvThread Enter!");
    int ret = 0;
    int inc = 0;
    dma_info_packet info;
    int recvCount = 0;

    UpperDataProtocolType_t protocolData = {};

    ret = masterCtrlDma1_.dmaHandle->Init();
    if (ret < 0) {
        FWLOG_ERROR("MasterCtrlDma1RecvThread DMA init failed");
        MasterCtrlDma1RecvThreadQuite_ = true;
        return ;
    } else {
        FWLOG_INFO("Dma1 init is ok!");
    }

    masterCtrlDma1_.recvRingBuf->Reset();
    masterCtrlDma1_.dmaHandle->NewDmaInfo(&info, 0);
    int * productor_addr = masterCtrlDma1_.recvRingBuf->GetProductorAddr();

    masterCtrlDma1_.dmaHandle->InsertEntry(&info, productor_addr, masterCtrlDma1_.recvRingBuf->GetUnitSize());
    info.entry_num = masterCtrlDma1_.recvRingBuf->GetCapacity();

    int last_dma_count = masterCtrlDma1_.dmaHandle->GetRecvCount();

    masterCtrlDma1_.dmaHandle->SendDmaInfo(&info);


    while (!MasterCtrlDma1RecvThreadQuite_)
    {
        ret = masterCtrlDma1_.dmaHandle->SelectBlock();
        if (ret <= 0) {
            continue;
        }

        inc = masterCtrlDma1_.dmaHandle->GetRecvCount() - last_dma_count;
        last_dma_count = masterCtrlDma1_.dmaHandle->GetRecvCount();

#if COMPUTE_DEVICE_CTRL_DEBUG_EN
        FWLOG_INFO("## Get %d block dma1 data ##", inc);
#endif

        for(int i = 0; i < inc; i++) { 
            uint8_t* base = reinterpret_cast<uint8_t*>(masterCtrlDma1_.virtual_addr);
            size_t off_bytes = (size_t)masterCtrlDma1_.recvRingBuf->GetStartAddr();
            int bytes_to_copy = masterCtrlDma1_.recvRingBuf->GetUnitSize();
            static long long total = 0;

            if (compressDownEn_.load()) {
                /* 数据发送到 WorkManager */
                protocolData.devId = DEVICE_ID_UPPER_DMA_DATA;
                protocolData.dmaData.dmaDataAddr = (char *)(base + off_bytes);
                protocolData.dmaData.dmaDataLen = bytes_to_copy;
                WorkManager::GetInstance()->SetProtocolData(protocolData, WORK_MANAGER_TYPE_DATA);
            }
            
            total += bytes_to_copy;

            masterCtrlDma1_.recvRingBuf->ProductorInc(1);
        }

    }

    masterCtrlDma1_.dmaHandle->StopDma();

    masterCtrlDma1_.dmaHandle->DeInit();
    FWLOG_INFO("MasterCtrlDma1RecvThread Exit!");
}



/**
 * @brief 主控板DMA2接收线程
 */
void ComputeDeviceCtrl::MasterCtrlDma2RecvThread(void)
{   
    FWLOG_INFO("MasterCtrlDma2RecvThread Enter!");
    int ret = 0;
    int inc = 0;
    dma_info_packet info;
    int recvCount = 0;

    UpperDataProtocolType_t protocolData = {};

    ret = masterCtrlDma2_.dmaHandle->Init();
    if (ret < 0) {
        FWLOG_ERROR("MasterCtrlDma2RecvThread DMA init failed");
        MasterCtrlDma2RecvThreadQuite_ = true;
        return ;
    } else {
        FWLOG_INFO("Dma2 init is ok!");
    }

    masterCtrlDma2_.recvRingBuf->Reset();
    masterCtrlDma2_.dmaHandle->NewDmaInfo(&info, 0);
    int * productor_addr = masterCtrlDma2_.recvRingBuf->GetProductorAddr();

    masterCtrlDma2_.dmaHandle->InsertEntry(&info, productor_addr, masterCtrlDma2_.recvRingBuf->GetUnitSize());
    info.entry_num = masterCtrlDma2_.recvRingBuf->GetCapacity();

    int last_dma_count = masterCtrlDma2_.dmaHandle->GetRecvCount();

    masterCtrlDma2_.dmaHandle->SendDmaInfo(&info);


    while (!MasterCtrlDma2RecvThreadQuite_)
    {
        ret = masterCtrlDma2_.dmaHandle->SelectBlock();
        if (ret <= 0) {
            continue;
        }

        inc = masterCtrlDma2_.dmaHandle->GetRecvCount() - last_dma_count;
        last_dma_count = masterCtrlDma2_.dmaHandle->GetRecvCount();

#if COMPUTE_DEVICE_CTRL_DEBUG_EN
        FWLOG_INFO("## Get %d block dma2 data ##", inc);
#endif

        for(int i = 0; i < inc; i++) { 
            uint8_t* base = reinterpret_cast<uint8_t*>(masterCtrlDma2_.virtual_addr);
            size_t off_bytes = (size_t)masterCtrlDma2_.recvRingBuf->GetStartAddr();
            int bytes_to_copy = masterCtrlDma2_.recvRingBuf->GetUnitSize();
            static long long total = 0;

            if (compressDownEn_.load()) {
                /* 数据发送到 WorkManager */
                protocolData.devId = DEVICE_ID_UPPER_DMA_DATA;
                protocolData.dmaData.dmaDataAddr = (char *)(base + off_bytes);
                protocolData.dmaData.dmaDataLen = bytes_to_copy;
                WorkManager::GetInstance()->SetProtocolData(protocolData, WORK_MANAGER_TYPE_DATA);
            }
            
            total += bytes_to_copy;

            masterCtrlDma2_.recvRingBuf->ProductorInc(1);
        }

    }

    masterCtrlDma2_.dmaHandle->StopDma();

    masterCtrlDma2_.dmaHandle->DeInit();
    FWLOG_INFO("MasterCtrlDma2RecvThread Exit!");
}




/**
 * @brief 主控板单个GPIO初始化辅助函数
 * @param [in] info: GPIO信息结构体
 * @param [out] gpio_ptr: GPIO控制对象的unique_ptr引用
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceCtrl::MasterCtrlZynqGpioInit(ZynqGpioCtrlInfoType_t &info, 
                                             std::unique_ptr<ZynqGpioCtrl> &gpio_ptr)
{
    gpio_ptr = std::make_unique<ZynqGpioCtrl>(info);
    if (!gpio_ptr) {
        FWLOG_ERROR("%s gpio make failed!", info.gpio_fun_name.c_str());
        return FW_ERROR;
    }
    
    int ret = gpio_ptr->ZynqGpioInit();
    if (ret != FW_SUCCESS) {
        FWLOG_ERROR("%s gpio init failed!", info.gpio_fun_name.c_str());
        gpio_ptr.reset();
        return FW_ERROR;
    }
    
    FWLOG_INFO("%s gpio init success, offset: %d, id: %d", 
                info.gpio_fun_name.c_str(), info.gpio_offset_id, 
                info.gpio_base_id + info.gpio_offset_id);
    return FW_SUCCESS;
}

/**
 * @brief 主控板GPIO初始化
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceCtrl::MasterCtrlGpioInit(void)
{
#define MASTER_CTRL_BORD_PS_GPIO_BASE       (306)   /**< 主控板PS GPIO 基地址 - 该值从系统中读取来的 */
    
    int ret = FW_SUCCESS;
    ZynqGpioCtrlInfoType_t info = {};
    
    // 统一设置GPIO基础属性
    info.gpio_direction = ZYNQ_GPIO_DIRECTION_OUT;  // 所有GPIO都配置为输出
    info.gpio_base_id = MASTER_CTRL_BORD_PS_GPIO_BASE;
    
    do {
        // 1. 存储板电源
        info.gpio_offset_id = 37;
        info.gpio_fun_name = "save board power";
        info.gpio_out_def_value = 0;
        ret = MasterCtrlZynqGpioInit(info, masterCtrlGpioList_.save_power);
        if (ret != FW_SUCCESS) {
            break;
        }
        
        // 2. 接口板1电源
        info.gpio_offset_id = 27;
        info.gpio_fun_name = "interface1 power";
        info.gpio_out_def_value = 0;
        ret = MasterCtrlZynqGpioInit(info, masterCtrlGpioList_.interface1_power);
        if (ret != FW_SUCCESS) {
            break;
        }
        
        // 3. 接口板2电源
        info.gpio_offset_id = 29;
        info.gpio_fun_name = "interface2 power";
        info.gpio_out_def_value = 0;
        ret = MasterCtrlZynqGpioInit(info, masterCtrlGpioList_.interface2_power);
        if (ret != FW_SUCCESS) {
            break;
        }
        
        // 4. 接口板3电源
        info.gpio_offset_id = 36;
        info.gpio_fun_name = "interface3 power";
        info.gpio_out_def_value = 0;
        ret = MasterCtrlZynqGpioInit(info, masterCtrlGpioList_.interface3_power);
        if (ret != FW_SUCCESS) {
            break;
        }
        
        // 5. AI板电源
        info.gpio_offset_id = 59;
        info.gpio_fun_name = "ai board power";
        info.gpio_out_def_value = 0;
        ret = MasterCtrlZynqGpioInit(info, masterCtrlGpioList_.ai_power);
        if (ret != FW_SUCCESS) {
            break;
        }
        
        // 6. 相机1电源
        info.gpio_offset_id = 28;
        info.gpio_fun_name = "camera1 power";
        info.gpio_out_def_value = 0;
        ret = MasterCtrlZynqGpioInit(info, masterCtrlGpioList_.camera1_power);
        if (ret != FW_SUCCESS) {
            break;
        }
        
        // 7. 相机2电源
        info.gpio_offset_id = 34;
        info.gpio_fun_name = "camera2 power";
        info.gpio_out_def_value = 0;
        ret = MasterCtrlZynqGpioInit(info, masterCtrlGpioList_.camera2_power);
        if (ret != FW_SUCCESS) {
            break;
        }
        
        // 8. 相机3电源
        info.gpio_offset_id = 32;
        info.gpio_fun_name = "camera3 power";
        info.gpio_out_def_value = 0;
        ret = MasterCtrlZynqGpioInit(info, masterCtrlGpioList_.camera3_power);
        if (ret != FW_SUCCESS) {
            break;
        }
        
        // 9. 相机4电源
        info.gpio_offset_id = 58;
        info.gpio_fun_name = "camera4 power";
        info.gpio_out_def_value = 0;
        ret = MasterCtrlZynqGpioInit(info, masterCtrlGpioList_.camera4_power);
        if (ret != FW_SUCCESS) {
            break;
        }
        
        // 10. 相机5电源
        info.gpio_offset_id = 43;
        info.gpio_fun_name = "camera5 power";
        info.gpio_out_def_value = 0;
        ret = MasterCtrlZynqGpioInit(info, masterCtrlGpioList_.camera5_power);
        if (ret != FW_SUCCESS) {
            break;
        }
        
        // 11. 相机6电源
        info.gpio_offset_id = 42;
        info.gpio_fun_name = "camera6 power";
        info.gpio_out_def_value = 0;
        ret = MasterCtrlZynqGpioInit(info, masterCtrlGpioList_.camera6_power);
        if (ret != FW_SUCCESS) {
            break;
        }
        
        // 12. 相机7电源
        info.gpio_offset_id = 39;
        info.gpio_fun_name = "camera7 power";
        info.gpio_out_def_value = 0;
        ret = MasterCtrlZynqGpioInit(info, masterCtrlGpioList_.camera7_power);
        if (ret != FW_SUCCESS) {
            break;
        }
        
        // 13. 相机8电源
        info.gpio_offset_id = 26;
        info.gpio_fun_name = "camera8 power";
        info.gpio_out_def_value = 0;
        ret = MasterCtrlZynqGpioInit(info, masterCtrlGpioList_.camera8_power);
        if (ret != FW_SUCCESS) {
            break;
        }
        
        // 14. 矫正仪器电源
        info.gpio_offset_id = 30;
        info.gpio_fun_name = "corrective device power";
        info.gpio_out_def_value = 1;
        ret = MasterCtrlZynqGpioInit(info, masterCtrlGpioList_.corrective_dev_power);
        if (ret != FW_SUCCESS) {
            break;
        }
        
        // 15. POS电源
        info.gpio_offset_id = 31;
        info.gpio_fun_name = "pos power";
        info.gpio_out_def_value = 1;
        ret = MasterCtrlZynqGpioInit(info, masterCtrlGpioList_.pos_power);
        if (ret != FW_SUCCESS) {
            break;
        }
        
        // 16. ADC芯片电源
        info.gpio_offset_id = 33;
        info.gpio_fun_name = "ADC power";
        info.gpio_out_def_value = 1;
        ret = MasterCtrlZynqGpioInit(info, masterCtrlGpioList_.adc_power);
        if (ret != FW_SUCCESS) {
            break;
        }
        
        
        FWLOG_INFO("All master control GPIOs initialized successfully");
        
    } while (0);

    return ret;
}


/**
 * @brief 接口板复位
 * @note 接口板上下电C2C会断开,需要重新复位接口板
 * @param [in] interfaceId: 接口板ID, 0-2
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceCtrl::MasterCtrlResetInterfaceBoard(int interfaceId)
{
    int ret = FW_SUCCESS;
    uint64_t intf_rstn_reg = 0;
    uint64_t c2c_aresetn_reg = 0;
    uint64_t pma_init_reg = 0;
    uint64_t rst_pb_reg = 0;

    do {

        if (interfaceId != 0 && interfaceId != 1 && interfaceId != 2) {
            FWLOG_ERROR("Invalid param, interface id mast [0 - 2]!");
            ret = FW_ERROR;
            break;
        }

        switch (interfaceId) {
            case 0: {
                intf_rstn_reg = MASTER_CTRL_FPGA_REG_BASE + (0x10 * 4);
                c2c_aresetn_reg = MASTER_CTRL_FPGA_REG_BASE + (0x20 * 4);
                pma_init_reg = MASTER_CTRL_FPGA_REG_BASE + (0x50 * 4);
                rst_pb_reg = MASTER_CTRL_FPGA_REG_BASE + (0x51 * 4);
                break;
            }
            case 1: {
                intf_rstn_reg = MASTER_CTRL_FPGA_REG_BASE + (0x11 * 4);
                c2c_aresetn_reg = MASTER_CTRL_FPGA_REG_BASE + (0x21 * 4);
                pma_init_reg = MASTER_CTRL_FPGA_REG_BASE + (0x52 * 4);
                rst_pb_reg = MASTER_CTRL_FPGA_REG_BASE + (0x53 * 4);
                break;
            }
            case 2: {
                intf_rstn_reg = MASTER_CTRL_FPGA_REG_BASE + (0x12 * 4);
                c2c_aresetn_reg = MASTER_CTRL_FPGA_REG_BASE + (0x22 * 4);
                pma_init_reg = MASTER_CTRL_FPGA_REG_BASE + (0x54 * 4);
                rst_pb_reg = MASTER_CTRL_FPGA_REG_BASE + (0x55 * 4);
                break;
            }
        }

        DevmemWrite(intf_rstn_reg,   0);
        DevmemWrite(pma_init_reg,    1);
        DevmemWrite(c2c_aresetn_reg, 0);
        DevmemWrite(rst_pb_reg,      1);
        sleep(1);

        DevmemWrite(intf_rstn_reg,   1);
        sleep(2);
        DevmemWrite(pma_init_reg,    0);
        sleep(1);
        DevmemWrite(c2c_aresetn_reg, 1);
        sleep(1);
        DevmemWrite(rst_pb_reg,      0);
        sleep(1);

        FWLOG_INFO("Master ctrl reset interface %d", interfaceId + 1);
    } while (0);
    return ret;
}




/**
 * @brief 主控板风扇控制
 * @param [in] speedLevel: 风扇转速等级，参考MasterCtrlFanSpeedLevelType_e枚举
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceCtrl::MasterCtrlFanCtrl(MasterCtrlFanSpeedLevelType_e speedLevel)
{
#define MASTER_CTRL_FAN_CTRL_ADDR       (0xa0000000)    /**< 主控风扇控制寄存器地址 */
    int ret = FW_SUCCESS;
    int *master_ctrl_fan = nullptr;
    int fanSpeed = 0;

    do {

        master_ctrl_fan = hardware::MapAddrPhy2Vir(MASTER_CTRL_FAN_CTRL_ADDR, sizeof(uint32_t));
        if (!master_ctrl_fan) {
            FWLOG_ERROR("Map master ctrl fan phy addr failed:%x", MASTER_CTRL_FAN_CTRL_ADDR);
            ret = FW_ERROR;
            break;
        }

        switch(speedLevel) {
            case MASTER_CTRL_FAN_SPEED_LEVEL_0:   fanSpeed = 2048; break;
            case MASTER_CTRL_FAN_SPEED_LEVEL_30:  fanSpeed = 1600; break;
            case MASTER_CTRL_FAN_SPEED_LEVEL_50:  fanSpeed = 1024; break;
            case MASTER_CTRL_FAN_SPEED_LEVEL_80:  fanSpeed = 600;  break; 
            case MASTER_CTRL_FAN_SPEED_LEVEL_100: fanSpeed = 0;    break;    
        }

        telemetryData.fan_speed = speedLevel;

        memcpy((void *)master_ctrl_fan, &fanSpeed, sizeof(int));
        FWLOG_INFO("Master ctrl set fan speed %d success!", fanSpeed);


    } while (0);

    if (master_ctrl_fan) {
        hardware::UnMapAddrPhy2Vir(master_ctrl_fan, sizeof(uint32_t));
    }

    return ret;
}

/**
 * @brief 电源控制回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceCtrl::MasterCtrlPower(UpperDataProtocolType_t &data, void *userData)
{
    uint8_t cmd = 0;
    uint32_t value = 0;

    ComputeDeviceCtrl *computeCtrl = (ComputeDeviceCtrl *)userData;

    UpperDataProtocolType_t protocolData = {0};

    FWLOG_INFO("The MasterCtrlPower callback enter!");

    do {

        try {
            cmd = data.frame.at(8);
            value = (cmd == 0xFF) ? 1 : 0;
        } catch(...) {
            FWLOG_ERROR("The MasterCtrlPower cmd parse failed!");
            WorkManager::GetInstance()->ProcessCMDResponse(data, CMD_RESPONSE_INVALID_CMD);
            break;
        }

        switch(data.cmdId){
            case CTRL_CMD_POWER_CAMERA: {

                uint32_t cameraValue[8] = {0};

                for (size_t i = 0; i < 8; i++) {
                    cameraValue[i] = (cmd >> i) & 0x01;
                }

                computeCtrl->masterCtrlGpioList_.camera1_power->ZynqGpioSetValue(cameraValue[7]);
                computeCtrl->masterCtrlGpioList_.camera2_power->ZynqGpioSetValue(cameraValue[6]);
                computeCtrl->masterCtrlGpioList_.camera3_power->ZynqGpioSetValue(cameraValue[5]);
                computeCtrl->masterCtrlGpioList_.camera4_power->ZynqGpioSetValue(cameraValue[4]);
                computeCtrl->masterCtrlGpioList_.camera5_power->ZynqGpioSetValue(cameraValue[3]);
                computeCtrl->masterCtrlGpioList_.camera6_power->ZynqGpioSetValue(cameraValue[2]);
                computeCtrl->masterCtrlGpioList_.camera7_power->ZynqGpioSetValue(cameraValue[1]);
                computeCtrl->masterCtrlGpioList_.camera8_power->ZynqGpioSetValue(cameraValue[0]);
                FWLOG_INFO("Set camera power list: %d %d %d %d %d %d %d %d", cameraValue[7], cameraValue[6], cameraValue[5], cameraValue[4], \
                                                                             cameraValue[3], cameraValue[2], cameraValue[1], cameraValue[0]);


                /* 设置相机上下电状态，用于遥测回复 */
                computeCtrl->telemetryData.photo_power_status = cmd;
                WorkManager::GetInstance()->ProcessCMDResponse(data, CMD_RESPONSE_SUCCESS);
                break;
            }
            case CTRL_CMD_POWER_INTERFACE_1: {
                computeCtrl->masterCtrlGpioList_.interface1_power->ZynqGpioSetValue(value);

                /* 如果重新上下电,需要复位接口板 */
                if (cmd == 0xFF) {
                    computeCtrl->MasterCtrlResetInterfaceBoard(0);
                }

                /* 给接口板发送上下电信号 */
                if (cmd == 0xFF) {
                    protocolData.devId = DEVICE_ID_IF1_BOARD;
                    protocolData.cmdId = INTERFACE_CMD_INTERNAL_POWER_UP;
                    WorkManager::GetInstance()->SetProtocolData(protocolData, WORK_MANAGER_TYPE_CMD);
                } else {
                    protocolData.devId = DEVICE_ID_IF1_BOARD;
                    protocolData.cmdId = INTERFACE_CMD_INTERNAL_POWER_DOWN;
                    WorkManager::GetInstance()->SetProtocolData(protocolData, WORK_MANAGER_TYPE_CMD);
                }

                /* 设置接口板上下电状态，用于遥测回复 */
                computeCtrl->telemetryData.interface1_status = cmd;
                FWLOG_INFO("Interface 1 set %d value success!", value);
                break;
            }
            case CTRL_CMD_POWER_INTERFACE_2: {
                computeCtrl->masterCtrlGpioList_.interface2_power->ZynqGpioSetValue(value);

                /* 如果重新上下电,需要复位接口板 */
                if (cmd == 0xFF) {
                    computeCtrl->MasterCtrlResetInterfaceBoard(1);
                }


                /* 给接口板发送上下电信号 */
                if (cmd == 0xFF) {
                    protocolData.devId = DEVICE_ID_IF2_BOARD;
                    protocolData.cmdId = INTERFACE_CMD_INTERNAL_POWER_UP;
                    WorkManager::GetInstance()->SetProtocolData(protocolData, WORK_MANAGER_TYPE_CMD);
                } else {
                    protocolData.devId = DEVICE_ID_IF2_BOARD;
                    protocolData.cmdId = INTERFACE_CMD_INTERNAL_POWER_DOWN;
                    WorkManager::GetInstance()->SetProtocolData(protocolData, WORK_MANAGER_TYPE_CMD);
                }

                /* 设置接口板上下电状态，用于遥测回复 */
                computeCtrl->telemetryData.interface2_status = cmd;
                FWLOG_INFO("Interface 2 set %d value success!", value);
                break;
            }
            case CTRL_CMD_POWER_INTERFACE_3: {
                computeCtrl->masterCtrlGpioList_.interface3_power->ZynqGpioSetValue(value);

                /* 如果重新上下电,需要复位接口板 */
                if (cmd == 0xFF) {
                    computeCtrl->MasterCtrlResetInterfaceBoard(2);
                }

                /* 给接口板发送上下电信号 */
                if (cmd == 0xFF) {
                    protocolData.devId = DEVICE_ID_IF3_BOARD;
                    protocolData.cmdId = INTERFACE_CMD_INTERNAL_POWER_UP;
                    WorkManager::GetInstance()->SetProtocolData(protocolData, WORK_MANAGER_TYPE_CMD);
                } else {
                    protocolData.devId = DEVICE_ID_IF3_BOARD;
                    protocolData.cmdId = INTERFACE_CMD_INTERNAL_POWER_DOWN;
                    WorkManager::GetInstance()->SetProtocolData(protocolData, WORK_MANAGER_TYPE_CMD);
                }


                /* 设置接口板上下电状态，用于遥测回复 */
                computeCtrl->telemetryData.interface3_status = cmd;
                FWLOG_INFO("Interface 3 set %d value success!", value);
                break;
            }
            case CTRL_CMD_POWER_SAVE: {
                computeCtrl->masterCtrlGpioList_.save_power->ZynqGpioSetValue(value);

                /* 设置存储板上下电状态，用于遥测回复 */
                computeCtrl->telemetryData.save_power_status = cmd;

                /* 重置存储板温度状态，避免重复警告 */
                computeCtrl->telemetryData.save_temperature_status = 0;
                WorkManager::GetInstance()->ProcessCMDResponse(data, CMD_RESPONSE_SUCCESS);

                FWLOG_INFO("Save board set %d value success!", value);
                break;
            }
            case CTRL_CMD_POWER_AI:
                computeCtrl->masterCtrlGpioList_.ai_power->ZynqGpioSetValue(value);

                /* 设置接口板上下电状态，用于遥测回复 */
                computeCtrl->telemetryData.ai_status = cmd;
                WorkManager::GetInstance()->ProcessCMDResponse(data, CMD_RESPONSE_SUCCESS);
                FWLOG_INFO("Ai board set %d value success!", value);
                break;

            default: {
                FWLOG_ERROR("The %04X type not power ctrl ID!", data.cmdId);
                WorkManager::GetInstance()->ProcessCMDResponse(data, CMD_RESPONSE_INVALID_CMD);
                break;
            }
        }
    } while (0);
}



/**
 * @brief 风扇转速控制回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceCtrl::MasterCtrlFanSpeed(UpperDataProtocolType_t &data, void *userData)
{
    uint8_t cmd = 0;

    ComputeDeviceCtrl *computeCtrl = (ComputeDeviceCtrl *)userData;
    CMDResponseErrCodeType_e errCode = CMD_RESPONSE_SUCCESS;
    int ret = 0;

    FWLOG_INFO("The MasterCtrlPower callback enter!");

    do {

        try {
            cmd = data.frame.at(8);
        } catch(...) {
            FWLOG_ERROR("The MasterCtrlFanSpeed cmd parse failed!");
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }

        if (cmd < MASTER_CTRL_FAN_SPEED_LEVEL_0 || cmd > MASTER_CTRL_FAN_SPEED_LEVEL_100) {
            FWLOG_ERROR("Invalid param!");
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }

        ret = computeCtrl->MasterCtrlFanCtrl((MasterCtrlFanSpeedLevelType_e)cmd);
        if (ret != FW_SUCCESS) {
            FWLOG_ERROR("Set master ctrl fan speed level %d failed!", cmd);
            errCode = CMD_RESPONSE_UNKNOW_ERROR;
            break;
        }

    } while (0);

    WorkManager::GetInstance()->ProcessCMDResponse(data, errCode);

}

/**
 * @brief 压缩下穿回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceCtrl::MasterCtrlCompressDown(UpperDataProtocolType_t &data, void *userData)
{
    FWLOG_INFO("The MasterCtrlCompressDown callback enter!");

    uint8_t cmd = 0;
    uint8_t interface_id = 0;

    ComputeDeviceCtrl *computeCtrl = (ComputeDeviceCtrl *)userData;
    CMDResponseErrCodeType_e errCode = CMD_RESPONSE_SUCCESS;

    do {

        try {
            cmd = data.frame.at(8);
            interface_id = data.frame.at(9);
        } catch(...) {
            FWLOG_ERROR("The MasterCtrlCompressDown cmd parse failed!");
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }

        if (cmd != 0x00 && cmd != 0x01) {
            FWLOG_ERROR("Invalid cmd param! cmd:%d", cmd);
            errCode = CMD_RESPONSE_UNKNOW_ERROR;
            break;
        }

        if (interface_id != 1 && interface_id != 2 && interface_id != 3) {
            FWLOG_ERROR("Invalid cmd param! interface_id:%d", interface_id);
            errCode = CMD_RESPONSE_UNKNOW_ERROR;
            break;
        }


        if (cmd == 0x01) {

            if (computeCtrl->compressDownStatus > MASTER_CTRL_CD_STATUS_IDLE && computeCtrl->compressDownStatus < MASTER_CTRL_CD_STATUS_STOP) {
                FWLOG_ERROR("The compress down is repeat start, please stop retay!");
                errCode = CMD_RESPONSE_MASTER_COMPRESS_DOWN_REPEAT_START;
                break;
            }

            if (interface_id == 1) {
                computeCtrl->MasterCtrlDma0RecvThread_ = new std::thread(std::bind(&ComputeDeviceCtrl::MasterCtrlDma0RecvThread, computeCtrl));
                if (!computeCtrl->MasterCtrlDma0RecvThread_) {
                    FWLOG_ERROR("Thread MasterCtrlDma0RecvThread create failed!");
                    computeCtrl->MasterCtrlDma0RecvThreadQuite_ = true;
                    errCode = CMD_RESPONSE_UNKNOW_ERROR;
                    break;
                } else {
                    computeCtrl->MasterCtrlDma0RecvThreadQuite_ = false;
                    computeCtrl->compressDownStatus = MASTER_CTRL_CD_STATUS_INTERFACE1;
                }
            } else if (interface_id == 2) {
                computeCtrl->MasterCtrlDma1RecvThread_ = new std::thread(std::bind(&ComputeDeviceCtrl::MasterCtrlDma1RecvThread, computeCtrl));
                if (!computeCtrl->MasterCtrlDma1RecvThread_) {
                    FWLOG_ERROR("Thread MasterCtrlDma1RecvThread create failed!");
                    computeCtrl->MasterCtrlDma1RecvThreadQuite_ = true;
                    errCode = CMD_RESPONSE_UNKNOW_ERROR;
                    break;
                } else {
                    computeCtrl->MasterCtrlDma1RecvThreadQuite_ = false;
                    computeCtrl->compressDownStatus = MASTER_CTRL_CD_STATUS_INTERFACE2;
                }
            } else {
                computeCtrl->MasterCtrlDma2RecvThread_ = new std::thread(std::bind(&ComputeDeviceCtrl::MasterCtrlDma2RecvThread, computeCtrl));
                if (!computeCtrl->MasterCtrlDma2RecvThread_) {
                    FWLOG_ERROR("Thread MasterCtrlDma2RecvThread create failed!");
                    computeCtrl->MasterCtrlDma2RecvThreadQuite_ = true;
                    errCode = CMD_RESPONSE_UNKNOW_ERROR;
                    break;
                } else {
                    computeCtrl->MasterCtrlDma2RecvThreadQuite_ = false;
                    computeCtrl->compressDownStatus = MASTER_CTRL_CD_STATUS_INTERFACE3;
                }
            }


            computeCtrl->SetDmaStartFpgaReg();
            computeCtrl->compressDownEn_ = true;
            FWLOG_INFO("Master ctrl enable compress down!");
        } else {

            computeCtrl->MasterCtrlDma0RecvThreadQuite_ = true;
            DestoryThread(computeCtrl->MasterCtrlDma0RecvThread_);

            computeCtrl->MasterCtrlDma1RecvThreadQuite_ = true;
            DestoryThread(computeCtrl->MasterCtrlDma1RecvThread_);

            computeCtrl->MasterCtrlDma2RecvThreadQuite_ = true;
            DestoryThread(computeCtrl->MasterCtrlDma2RecvThread_);

#if 0
            /**
             * @note 通知上位机清空下DMA发送缓冲区，避免下次传输污染
             */
            data.devId = DEVICE_ID_UPPER_CTRL_DMA_CLEAR;
            WorkManager::GetInstance()->SetProtocolData(data, WORK_MANAGER_TYPE_CMD);
#endif

            computeCtrl->SetDmaStopFpgaReg();
            computeCtrl->compressDownEn_ = false;
            computeCtrl->compressDownStatus = MASTER_CTRL_CD_STATUS_STOP;
            FWLOG_INFO("Master ctrl disable compress down!");
        }

    } while (0);

    WorkManager::GetInstance()->ProcessCMDResponse(data, errCode);

}


/**
 * @brief 设置相机曝光时间回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceCtrl::MasterCtrlSetCameraExp(UpperDataProtocolType_t &data, void *userData)
{

    UpperDataProtocolType_t protocolData = {0};
    uint8_t selectCamera = 0;

    protocolData.cmdId = INTERFACE_CMD_INTERNAL_SET_CAMERA_EXP;
    protocolData.frame = data.frame;

    try {
        selectCamera = data.frame.at(8);
    } catch(...) {
        FWLOG_ERROR("The InterfaceSetCameraExp cmd parse failed!");
        WorkManager::GetInstance()->ProcessCMDResponse(data, CMD_RESPONSE_INVALID_CMD);
        return ;
    }

    uint32_t selectCameraBuf[8] = {0};
    for (size_t i = 0; i < 8; i++) {
        selectCameraBuf[i] = (selectCamera >> i) & 0x01;
    }

    // 命令转发
    if (selectCameraBuf[0] == 1 || selectCameraBuf[1] == 1 || selectCameraBuf[2] == 1) {
        protocolData.devId = DEVICE_ID_IF1_BOARD;
        WorkManager::GetInstance()->SetProtocolData(protocolData, WORK_MANAGER_TYPE_CMD);
    }

    if (selectCameraBuf[3] == 1 || selectCameraBuf[4] == 1 || selectCameraBuf[5] == 1) {
        protocolData.devId = DEVICE_ID_IF2_BOARD;
        WorkManager::GetInstance()->SetProtocolData(protocolData, WORK_MANAGER_TYPE_CMD);
    }

    if (selectCameraBuf[6] == 1 || selectCameraBuf[7] == 1) {
        protocolData.devId = DEVICE_ID_IF3_BOARD;
        WorkManager::GetInstance()->SetProtocolData(protocolData, WORK_MANAGER_TYPE_CMD);
    }
}

/**
 * @brief 设置相机测试模式回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceCtrl::MasterCtrlSetCameraDebugMode(UpperDataProtocolType_t &data, void *userData)
{
    UpperDataProtocolType_t protocolData = {0};
    uint8_t selectCamera = 0;

    protocolData.cmdId = INTERFACE_CMD_INTERNAL_CAMERA_DEBUG_MODE;
    protocolData.frame = data.frame;


    try {
        selectCamera = data.frame.at(8);
    } catch(...) {
        FWLOG_ERROR("The InterfaceSetCameraExp cmd parse failed!");
        WorkManager::GetInstance()->ProcessCMDResponse(data, CMD_RESPONSE_INVALID_CMD);
        return ;
    }

    uint32_t selectCameraBuf[8] = {0};
    for (size_t i = 0; i < 8; i++) {
        selectCameraBuf[i] = (selectCamera >> i) & 0x01;
    }

    // 命令转发
    if (selectCameraBuf[0] == 1 || selectCameraBuf[1] == 1 || selectCameraBuf[2] == 1) {
        protocolData.devId = DEVICE_ID_IF1_BOARD;
        WorkManager::GetInstance()->SetProtocolData(protocolData, WORK_MANAGER_TYPE_CMD);
    }

    if (selectCameraBuf[3] == 1 || selectCameraBuf[4] == 1 || selectCameraBuf[5] == 1) {
        protocolData.devId = DEVICE_ID_IF2_BOARD;
        WorkManager::GetInstance()->SetProtocolData(protocolData, WORK_MANAGER_TYPE_CMD);
    }

    if (selectCameraBuf[6] == 1 || selectCameraBuf[7] == 1) {
        protocolData.devId = DEVICE_ID_IF3_BOARD;
        WorkManager::GetInstance()->SetProtocolData(protocolData, WORK_MANAGER_TYPE_CMD);
    }
}

/**
 * @brief 设置相机触发模式回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceCtrl::MasterCtrlSetCameraSemMode(UpperDataProtocolType_t &data, void *userData)
{
    UpperDataProtocolType_t protocolData = {0};
    uint8_t selectCamera = 0;

    protocolData.cmdId = INTERFACE_CMD_INTERNAL_CAMERA_SEM_MODE;
    protocolData.frame = data.frame;


    try {
        selectCamera = data.frame.at(8);
    } catch(...) {
        FWLOG_ERROR("The InterfaceSetCameraExp cmd parse failed!");
        WorkManager::GetInstance()->ProcessCMDResponse(data, CMD_RESPONSE_INVALID_CMD);
        return ;
    }

    uint32_t selectCameraBuf[8] = {0};
    for (size_t i = 0; i < 8; i++) {
        selectCameraBuf[i] = (selectCamera >> i) & 0x01;
    }

    // 命令转发
    if (selectCameraBuf[0] == 1 || selectCameraBuf[1] == 1 || selectCameraBuf[2] == 1) {
        protocolData.devId = DEVICE_ID_IF1_BOARD;
        WorkManager::GetInstance()->SetProtocolData(protocolData, WORK_MANAGER_TYPE_CMD);
    }

    if (selectCameraBuf[3] == 1 || selectCameraBuf[4] == 1 || selectCameraBuf[5] == 1) {
        protocolData.devId = DEVICE_ID_IF2_BOARD;
        WorkManager::GetInstance()->SetProtocolData(protocolData, WORK_MANAGER_TYPE_CMD);
    }

    if (selectCameraBuf[6] == 1 || selectCameraBuf[7] == 1) {
        protocolData.devId = DEVICE_ID_IF3_BOARD;
        WorkManager::GetInstance()->SetProtocolData(protocolData, WORK_MANAGER_TYPE_CMD);
    }
}


/**
 * @brief 获取遥测回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceCtrl::MasterCtrlGetTelemetry(UpperDataProtocolType_t &data, void *userData)
{
    unsigned char telemetryBuf[256] = {0};
    UpperDataProtocolType_t telemetryProData = {0};
    int pos = 0;

    static uint16_t countNum = 0;
    /**
     * @note 遥测数据总长38字节,去除头2个字节,因此len长度应该是36
     */
    const uint8_t cmdLen = 36;

    uint8_t crc = 0;
    int crcOffset = 0;

    const uint16_t frameHead = ntohs(UPPER_NET_CMD_HEAD_TEL);

    ComputeDeviceCtrl *computeCtrl = (ComputeDeviceCtrl *)userData;
    uint16_t tmp = 0;
    uint32_t tmp_u32 = 0;
    char tmp_buf_u8[8] = {0};

    MasterCtrlPowerBoardType_t powerBoardVoltage = {0};

    FWLOG_INFO("The MasterCtrlGetTelemetry callback enter!");

    do {

        computeCtrl->GetPowerBoardVoltage(powerBoardVoltage);

        MasterCtrlTelemetryType_t telemetry = {
            .crc_status = 0,
            .photo_power_status = computeCtrl->telemetryData.photo_power_status,
            .save_power_status = computeCtrl->telemetryData.save_power_status,
            .interface1_status = computeCtrl->telemetryData.interface1_status,
            .interface2_status = computeCtrl->telemetryData.interface2_status,
            .interface3_status = computeCtrl->telemetryData.interface3_status,
            .ai_status = computeCtrl->telemetryData.ai_status,
            .save_temperature_status = computeCtrl->telemetryData.save_temperature_status,
            .fan_speed = computeCtrl->telemetryData.fan_speed,
            .power_12v_value = (uint32_t)(powerBoardVoltage.corrective_power_voltage * 100)
        };

        // 获取 fw 版本号
        memset(telemetry.fw_version, 0x00, sizeof(telemetry.fw_version));
        strncpy(telemetry.fw_version, ArmSoftwareVersion, sizeof(telemetry.fw_version));

        // 获取 fpga 版本号
        std::ostringstream oss;
        oss << std::hex << std::setw(8) << std::setfill('0') << DevmemRead(MASTER_CTRL_FPGA_REG_VERSION);
        strncpy(telemetry.fpga_version, oss.str().c_str(), sizeof(telemetry.fpga_version));

        memset(telemetryBuf, 0x0, sizeof(telemetryBuf));

        memcpy(telemetryBuf + pos, &frameHead, sizeof(uint16_t));
        pos += sizeof(uint16_t);
        
        /**
         * @note CRC计算范围暂不清楚，暂定 除去帧头所有字节计算
         */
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
        memcpy(telemetryBuf + pos, &telemetry.crc_status, sizeof(uint8_t));
        pos += sizeof(uint8_t);
        memcpy(telemetryBuf + pos, &telemetry.photo_power_status, sizeof(uint8_t));
        pos += sizeof(uint8_t);
        memcpy(telemetryBuf + pos, &telemetry.save_power_status, sizeof(uint8_t));
        pos += sizeof(uint8_t);
        memcpy(telemetryBuf + pos, &telemetry.interface1_status, sizeof(uint8_t));
        pos += sizeof(uint8_t);      
        memcpy(telemetryBuf + pos, &telemetry.interface2_status, sizeof(uint8_t));
        pos += sizeof(uint8_t);
        memcpy(telemetryBuf + pos, &telemetry.interface3_status, sizeof(uint8_t));
        pos += sizeof(uint8_t);
        memcpy(telemetryBuf + pos, &telemetry.ai_status, sizeof(uint8_t));
        pos += sizeof(uint8_t);          
        memcpy(telemetryBuf + pos, &telemetry.save_temperature_status, sizeof(uint8_t));
        pos += sizeof(uint8_t);
        memcpy(telemetryBuf + pos, &telemetry.fan_speed, sizeof(uint8_t));
        pos += sizeof(uint8_t);

        tmp_u32 = ntohl(telemetry.power_12v_value);
        memcpy(telemetryBuf + pos, &tmp_u32, sizeof(uint32_t));
        pos += sizeof(uint32_t);

        // 反转下字节序，上位机不是按照网络字节顺序解析的
        for (int i = 0; i < sizeof(telemetry.fw_version); i++) {
            tmp_buf_u8[i] = telemetry.fw_version[8 - i - 1];
        }
        memcpy(telemetryBuf + pos, tmp_buf_u8, sizeof(tmp_buf_u8));
        pos += sizeof(tmp_buf_u8);

        for (int i = 0; i < sizeof(telemetry.fpga_version); i++) {
            tmp_buf_u8[i] = telemetry.fpga_version[8 - i - 1];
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
         *       实际telemetryProData.frame原始数据内设备ID依然是主控板ID
         */
        telemetryProData.devId = DEVICE_ID_UPPER;

        /* 数据发送到 WorkManager */
        WorkManager::GetInstance()->SetProtocolData(telemetryProData, WORK_MANAGER_TYPE_CMD);

    } while (0);
}


/**
 * @brief 获取相机遥测回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceCtrl::MasterCtrlGetTelemetryCamera(UpperDataProtocolType_t &data, void *userData)
{
    unsigned char telemetryBuf[256] = {0};
    UpperDataProtocolType_t telemetryProData = {0};
    int pos = 0;

    static uint16_t countNum = 0;
    uint8_t devId = DEVICE_ID_MASTER_CTRL_CAMERA;
    /**
     * @note 遥测数据总长58字节,去除头2个字节,因此len长度应该是6 + 1 +（6 * 8）+ 1 = 56
     */
    const uint8_t cmdLen = 56;

    uint8_t crc = 0;
    int crcOffset = 0;

    const uint16_t frameHead = ntohs(UPPER_NET_CMD_HEAD_TEL);

    ComputeDeviceCtrl *computeCtrl = (ComputeDeviceCtrl *)userData;
    uint16_t tmp = 0;
    uint32_t tmp_u32 = 0;
    CameraConfigType_t config;

    FWLOG_INFO("The MasterCtrlGetTelemetryCamera callback enter!");

    do {
       
        int ret = ConfigManager::ReadCameraConfig(config);
        if (ret != FW_SUCCESS) {
            FWLOG_ERROR("Can't read camera config failed!");
            WorkManager::GetInstance()->ProcessCMDResponse(data, CMD_RESPONSE_CAMERA_CONFIG_VISIT_FAILED);
            return;
        }

        memset(telemetryBuf, 0x0, sizeof(telemetryBuf));

        memcpy(telemetryBuf + pos, &frameHead, sizeof(uint16_t));
        pos += sizeof(uint16_t);
        
        crcOffset = pos;

        tmp = ntohs(countNum);
        memcpy(telemetryBuf + pos, &tmp, sizeof(uint16_t));
        pos += sizeof(uint16_t);

        memcpy(telemetryBuf + pos, &cmdLen, sizeof(uint8_t));
        pos += sizeof(uint8_t);

        memcpy(telemetryBuf + pos, &devId, sizeof(uint8_t));
        pos += sizeof(uint8_t);

        tmp = ntohs(data.cmdId);
        memcpy(telemetryBuf + pos, &tmp, sizeof(uint16_t));
        pos += sizeof(uint16_t);

        memcpy(telemetryBuf + pos, &config.extTriggerSelect, sizeof(uint8_t));
        pos += sizeof(uint8_t);

        for (size_t i = 0; i < 8; i++) {
            memcpy(telemetryBuf + pos, &config.camera[i].triggerMode, sizeof(uint8_t));
            pos += sizeof(uint8_t);
            memcpy(telemetryBuf + pos, &config.camera[i].workMode, sizeof(uint8_t));
            pos += sizeof(uint8_t);

            tmp_u32 = ntohl(config.camera[i].expTime);
            memcpy(telemetryBuf + pos, &tmp_u32, sizeof(uint32_t));
            pos += sizeof(uint32_t);
        }

        crc = sum_crc(telemetryBuf + crcOffset, pos - crcOffset);
        memcpy(telemetryBuf + pos, &crc, sizeof(uint8_t));
        pos += sizeof(uint8_t);

        countNum ++;

        telemetryProData.frame.clear();
        telemetryProData.frame.insert(telemetryProData.frame.end(), telemetryBuf, telemetryBuf + pos);

        /**
         * @note 这里修改telemetryProData的设备ID为上位机，用于WorkManagerRecvThread能够正确转发
         *       实际telemetryProData.frame原始数据内设备ID依然是主控板ID
         */
        telemetryProData.devId = DEVICE_ID_UPPER;

        /* 数据发送到 WorkManager */
        WorkManager::GetInstance()->SetProtocolData(telemetryProData, WORK_MANAGER_TYPE_CMD);

    } while (0);
}



/**
 * @brief 存储板温度异常回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceCtrl::MasterCtrlSaveTemperatureAbnormal(UpperDataProtocolType_t &data, void *userData)
{

    ComputeDeviceCtrl *computeCtrl = (ComputeDeviceCtrl *)userData;

    FWLOG_INFO("The MasterCtrlSaveTemperatureAbnormal callback enter!");

    unsigned char protocolBuf[128] = {0};
    UpperDataProtocolType_t protocolData = {0};
    int pos = 0;

    const uint16_t frameHead = ntohs(UPPER_NET_CMD_HEAD_CTL);
    static uint16_t countNum = 0;
    /**
     * @note 命令数据总长10字节,去除头2个字节,因此len长度应该是8
     */
    const uint8_t cmdLen = 8;
    uint8_t devId = DEVICE_ID_MASTER_CTRL;
    uint16_t cmdId = CTRL_CMD_SAVE_TEMPERATURE_REPORT;
    uint8_t payload = 0xFF;

    uint8_t crc = 0;
    int crcOffset = 0;

    uint16_t tmp = 0;


    do {

        // 存储板下电
        computeCtrl->masterCtrlGpioList_.save_power->ZynqGpioSetValue(0);

        // 更新存储板温度状态，用于遥测回复
        computeCtrl->telemetryData.save_temperature_status = 1;
        computeCtrl->telemetryData.save_power_status = 0;

        memset(protocolBuf, 0x0, sizeof(protocolBuf));

        memcpy(protocolBuf + pos, &frameHead, sizeof(uint16_t));
        pos += sizeof(uint16_t);
        
        /**
         * @note CRC计算范围暂不清楚，暂定 除去帧头所有字节计算
         */
        crcOffset = pos;

        tmp = ntohs(countNum);
        memcpy(protocolBuf + pos, &tmp, sizeof(uint16_t));
        pos += sizeof(uint16_t);

        memcpy(protocolBuf + pos, &cmdLen, sizeof(uint8_t));
        pos += sizeof(uint8_t);
        memcpy(protocolBuf + pos, &devId, sizeof(uint8_t));
        pos += sizeof(uint8_t);

        tmp = ntohs(cmdId);
        memcpy(protocolBuf + pos, &tmp, sizeof(uint16_t));
        pos += sizeof(uint16_t);
        memcpy(protocolBuf + pos, &payload, sizeof(uint8_t));
        pos += sizeof(uint8_t);

        crc = sum_crc(protocolBuf + crcOffset, pos - crcOffset);
        memcpy(protocolBuf + pos, &crc, sizeof(uint8_t));
        pos += sizeof(uint8_t);

        countNum ++;

        protocolData.frame.clear();
        protocolData.frame.insert(protocolData.frame.end(), protocolBuf, protocolBuf + pos);

        /**
         * @note 这里修改protocolData的设备ID为上位机，用于WorkManagerRecvThread能够正确转发
         *       实际protocolData.frame原始数据内设备ID依然是主控板ID
         */
        protocolData.devId = DEVICE_ID_UPPER;

        /* 数据发送到 WorkManager */
        WorkManager::GetInstance()->SetProtocolData(protocolData, WORK_MANAGER_TYPE_CMD);

    } while (0);

}


/**
 * @brief 外触发周期选择回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceCtrl::MasterCtrlExtTriggerCycleSelect(UpperDataProtocolType_t &data, void *userData)
{
    FWLOG_INFO("The MasterCtrlExtTriggerCycleSelect callback enter!");

    ComputeDeviceCtrl *computeCtrl = (ComputeDeviceCtrl *)userData;
    uint8_t cmd = 0;
    uint32_t value = 0;

    CMDResponseErrCodeType_e errCode = CMD_RESPONSE_SUCCESS;

    CameraConfigType_t config;
    int ret = FW_SUCCESS;

    do {    

        try {
            cmd = data.frame.at(8);
        } catch(...) {
            FWLOG_ERROR("The MasterCtrlExtTriggerCycleSelect cmd parse failed!");
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }

        if (cmd != 0x00 && cmd != 0x01) {
            FWLOG_ERROR("Invalid param, payload [%02x] mast be 0:Auto, 1:Fixed!", cmd);
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }

        ret = ConfigManager::ReadCameraConfig(config);
        if (ret != FW_SUCCESS) {
            FWLOG_ERROR("Can't read camera config failed!");
            errCode = CMD_RESPONSE_CAMERA_CONFIG_VISIT_FAILED;
            break;
        }

        config.extTriggerSelect = (cmd == 0) ? CAMERA_EXT_TRIGGER_AUTO_CALCULATE : CAMERA_EXT_TRIGGER_FIXED_PARAM;

        ret = ConfigManager::WriteCameraConfig(config);
        if (ret != FW_SUCCESS) {
            FWLOG_ERROR("Can't read camera config failed!");
            errCode = CMD_RESPONSE_CAMERA_CONFIG_VISIT_FAILED;
            break;
        }

    } while (0);
    WorkManager::GetInstance()->ProcessCMDResponse(data, errCode);
}

/**
 * @brief 外触发周期参数设置回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceCtrl::MasterCtrlExtTriggerCycleSetParam(UpperDataProtocolType_t &data, void *userData)
{
#define EXT_TRIGGER_CYCLE_RATE                      (100)            /**< 外触发周期参数寄存器换算比例 */

    FWLOG_INFO("The MasterCtrlExtTriggerCycleSetParam callback enter!");

    ComputeDeviceCtrl *computeCtrl = (ComputeDeviceCtrl *)userData;

    uint32_t cmdPpsCyc = 0;
    uint32_t cmdPpsNCyc = 0;
    uint32_t value = 0;

    CMDResponseErrCodeType_e errCode = CMD_RESPONSE_SUCCESS;

    do {

        try {
            cmdPpsCyc = ((uint8_t)data.frame.at(8) << 24) | ((uint8_t)data.frame.at(9) << 16) | ((uint8_t)data.frame.at(10) << 8) | (uint8_t)data.frame.at(11);
            cmdPpsNCyc = ((uint8_t)data.frame.at(12) << 24) | ((uint8_t)data.frame.at(13) << 16) | ((uint8_t)data.frame.at(14) << 8) | (uint8_t)data.frame.at(15);
        } catch(...) {
            FWLOG_ERROR("The MasterCtrlExtTriggerCycleSetParam cmd parse failed!");
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }


        if (cmdPpsCyc < EXT_TRIGGER_CYCLE_PARAM_MIN || cmdPpsCyc > EXT_TRIGGER_CYCLE_PARAM_MAX) {
            FWLOG_ERROR("The MasterCtrlExtTriggerCycleSetParam cycle invalid param, mast [%d - %d]us!", EXT_TRIGGER_CYCLE_PARAM_MIN, EXT_TRIGGER_CYCLE_PARAM_MAX);
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }

        if (cmdPpsNCyc < EXT_TRIGGER_N_CYCLE_PARAM_MIN || cmdPpsNCyc > (cmdPpsCyc - 2)) {
            FWLOG_ERROR("The MasterCtrlExtTriggerCycleSetParam n cycle invalid param, mast [%d - %d]us!", EXT_TRIGGER_N_CYCLE_PARAM_MIN, cmdPpsCyc - 2);
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }

        computeCtrl->SetExtTriggerParamFpgaReg(cmdPpsCyc * EXT_TRIGGER_CYCLE_RATE, cmdPpsNCyc * EXT_TRIGGER_CYCLE_RATE);

        FWLOG_INFO("Ext trigger cycle set cycle[%d] ncycle[%d] us", cmdPpsCyc, cmdPpsNCyc);
    } while (0);

    WorkManager::GetInstance()->ProcessCMDResponse(data, errCode);
}


/**
 * @brief 外触发启动设置回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceCtrl::MasterCtrlExtTriggerStart(UpperDataProtocolType_t &data, void *userData)
{
    FWLOG_INFO("The MasterCtrlExtTriggerStart callback enter!");

    ComputeDeviceCtrl *computeCtrl = (ComputeDeviceCtrl *)userData;

    uint32_t cmd = 0;
    int ret = FW_SUCCESS;
    bool hasInternalTrigger = false;

    CMDResponseErrCodeType_e errCode = CMD_RESPONSE_SUCCESS;
    CameraConfigType_t config;


    do {

        try {
            cmd = data.frame.at(8);
        } catch(...) {
            FWLOG_ERROR("The MasterCtrlExtTriggerStart cmd parse failed!");
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }


        if (cmd != 0 && cmd != 1) {
            FWLOG_ERROR("The MasterCtrlExtTriggerStart invalid param, mast 0:start, 1:stop!");
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }


        ret = ConfigManager::ReadCameraConfig(config);
        if (ret != FW_SUCCESS) {
            FWLOG_ERROR("Can't read camera config failed!");
            errCode = CMD_RESPONSE_CAMERA_CONFIG_VISIT_FAILED;
            break;
        }

        
        for (size_t i = 0; i < ARRAY_SIZE(config.camera); i++) {
            if (config.camera[i].triggerMode == CAMERA_TRIGGER_INTERNAL) {
                hasInternalTrigger = true;
                break;
            }
        }

        if (cmd == 0 && hasInternalTrigger) {
            FWLOG_ERROR("Start Ext trigger failed, Now camera list has internal trigger mode!");
            errCode = CMD_RESPONSE_EXT_TRIGGER_HAS_INTERNAL;
            break;
        }

        if (cmd == 0) {
            DevmemWrite(MASTER_CTRL_FPGA_REG_PPS_EN,   1);
        } else {
            DevmemWrite(MASTER_CTRL_FPGA_REG_PPS_EN,   0);
        }

        FWLOG_INFO("Master ctrl ext trigger %s success", cmd ? "stop" : "start");

    } while (0);

    WorkManager::GetInstance()->ProcessCMDResponse(data, errCode); 
}


/**
 * @brief POS-GNSS数据发送回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceCtrl::MasterCtrlPosGnssSend(UpperDataProtocolType_t &data, void *userData)
{
    ComputeDeviceCtrl *computeMasterCtrl = (ComputeDeviceCtrl *)userData;

    if (!computeMasterCtrl) return;

    if (data.frame.size() < sizeof(GensunGnssFormatNeedDataType_t)) {
#if COMPUTE_DEVICE_CTRL_DEBUG_EN
        FWLOG_ERROR("MasterCtrlPosGnssSend frame too small: %zu", data.frame.size());
#endif
        return;
    }


    GensunGnssFormatNeedDataType_t Gnssdata{};
    try {
        std::memcpy(&Gnssdata, data.frame.data(), sizeof(Gnssdata));
    } catch(...) {
        FWLOG_ERROR("The MasterCtrlPosGnssSend data parse failed!");
        return;
    }


#if COMPUTE_DEVICE_CTRL_DEBUG_EN
    FWLOG_INFO("MasterCtrlPosGnssSend:");
    FWLOG_INFO("BLH      [%.6f %.6f %.6f]", Gnssdata.BLH[0], Gnssdata.BLH[1], Gnssdata.BLH[2]);
    FWLOG_INFO("deltaENH [%.6f %.6f %.6f]", Gnssdata.deltaENH[0], Gnssdata.deltaENH[1], Gnssdata.deltaENH[2]);
    FWLOG_INFO("VENH     [%.6f %.6f %.6f]", Gnssdata.VENH[0], Gnssdata.VENH[1], Gnssdata.VENH[2]);
    FWLOG_INFO("deltaVENH[%.6f %.6f %.6f]", Gnssdata.deltaVENH[0], Gnssdata.deltaVENH[1], Gnssdata.deltaVENH[2]);
    FWLOG_INFO("quality  [%d]", Gnssdata.quality);
#endif

    CameraConfigType_t config;
    int ret = ConfigManager::ReadCameraConfig(config);
    if (ret != FW_SUCCESS) {
        FWLOG_ERROR("Read camera config failed!");
        return;
    }

    bool hasInternalTrigger = false;

    for (size_t i = 0; i < ARRAY_SIZE(config.camera); i++) {
        if (config.camera[i].triggerMode == CAMERA_TRIGGER_INTERNAL) {
            hasInternalTrigger = true;
            break;
        }
    }

    // 所有相机都是外触发，并且外触发是自动计算
    if (hasInternalTrigger == false && config.extTriggerSelect == CAMERA_EXT_TRIGGER_AUTO_CALCULATE) {
 
        const double pixelSize = 5.5 * 1e-6;    // 像元尺寸 5.5um
        const double focalLength = 61 * 1e-3;   // 焦距 61mm

        /**
         * @todo: 速度和高度需要从POS中获取，如何转换需要郑老师给出
         */
        double velocity = 10;                   // 速度 m/s 
        double height = 10;                     // 高度m

        double integrationTime  = (height * pixelSize) / (velocity * focalLength);
        uint32_t integrationTimeUs = integrationTime * 1000000;

        if (integrationTimeUs < EXT_TRIGGER_CYCLE_PARAM_MIN || integrationTimeUs > EXT_TRIGGER_CYCLE_PARAM_MAX) {
            FWLOG_ERROR("The MasterCtrlPosGnssSend invalid value(%d), mast [%d - %d]us!", integrationTimeUs, EXT_TRIGGER_CYCLE_PARAM_MIN, EXT_TRIGGER_CYCLE_PARAM_MAX);
            return ;
        }

        uint32_t ppsCyc = integrationTimeUs;
        uint32_t ppsNCyc = integrationTimeUs / 4;

        computeMasterCtrl->SetExtTriggerParamFpgaReg(ppsCyc, ppsNCyc);
    }
}



int ComputeDeviceCtrl::GetRegistersInPath(const std::string xmlPath, const std::string& base_path)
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
 * @brief 设置FPGA寄存器 初始化DMA 
 */
void ComputeDeviceCtrl::SetDmaInitFpgaReg()
{
    std::string xmlPath = FIRMEWARE_APP_HOME_PATH + std::string("/") + MASTER_CTRL_BOARD_XML_PTAH;
    
    int regCnt = 0;
    for(int ch = 0; ch < 3; ch++)
    {
        std::string path = "/system/InitConfig/mod_seq_0/reg_seq_" + std::to_string(ch);
        regCnt += GetRegistersInPath(xmlPath, path);
    }

    std::string path = "/system/InitConfig/mod_seq_0/reg_seq_000";
    regCnt += GetRegistersInPath(xmlPath, path);

    FWLOG_INFO("InitConfig Success regCnt = %d",regCnt);
}

/**
 * @brief 设置FPGA寄存器 启动DMA传输
 */
void ComputeDeviceCtrl::SetDmaStartFpgaReg(){
    int regCnt = 0;
    std::string xmlPath = FIRMEWARE_APP_HOME_PATH + std::string("/") + MASTER_CTRL_BOARD_XML_PTAH;

    regCnt = GetRegistersInPath(xmlPath, "/system/StartSystem/mod_seq_2/reg_seq_0");

    FWLOG_INFO("StartSystem mod_seq_2 Success regCnt = %d",regCnt);

}

/**
 * @brief 设置FPGA寄存器 停止DMA传输
 */
void ComputeDeviceCtrl::SetDmaStopFpgaReg()
{
    int regCnt = 0;
    std::string xmlPath = FIRMEWARE_APP_HOME_PATH + std::string("/") + MASTER_CTRL_BOARD_XML_PTAH;


    regCnt = GetRegistersInPath(xmlPath, "/system/StopSystem/mod_seq_0/reg_seq_0");

    FWLOG_INFO("StartSystem mod_seq_1 Success regCnt = %d",regCnt);

}


/**
 * @brief 设置FPGA寄存器 外触发复位
 */
void ComputeDeviceCtrl::SetExtTriggerResetFpgaReg()
{
    DevmemWrite(MASTER_CTRL_FPGA_REG_PPS_RSTN,  0);
    usleep(10 * 1000);
    DevmemWrite(MASTER_CTRL_FPGA_REG_PPS_RSTN,  1);
    FWLOG_INFO("Set ext trigger reset reg success.");
}


/**
 * @brief 设置FPGA寄存器 ADC电源Spi复位
 */
void ComputeDeviceCtrl::SetPowerAdcSpiResetFpgaReg()
{
    DevmemWrite(MASTER_CTRL_FPGA_REG_SPI_RSTN,  0);
    usleep(10 * 1000);
    DevmemWrite(MASTER_CTRL_FPGA_REG_SPI_RSTN,  1);
    usleep(10 * 1000);
    DevmemWrite(MASTER_CTRL_FPGA_REG_SPI_EN,  1);
    FWLOG_INFO("Set power adc spi reset reg success.");
}


/**
 * @brief 设置FPGA寄存器 外触发参数
 * @param [in] ppsCyc: 外触发脉冲周期，单位us
 * @param [in] ppsNCyc: 外触发脉冲宽度，单位us
 */
void ComputeDeviceCtrl::SetExtTriggerParamFpgaReg(uint32_t ppsCyc, uint32_t ppsNCyc)
{
    DevmemWrite(MASTER_CTRL_FPGA_REG_PPS_CYC,   ppsCyc);
    DevmemWrite(MASTER_CTRL_FPGA_REG_PPS_N_CYC, ppsNCyc);
    DevmemWrite(MASTER_CTRL_FPGA_REG_PPS_FLAG,  1);
    usleep(10 * 1000);
    DevmemWrite(MASTER_CTRL_FPGA_REG_PPS_FLAG,  0);
}


/**
 * @brief 获取电源板电压
 * @param [out] volValue: 获取的电压值
 */
void ComputeDeviceCtrl::GetPowerBoardVoltage(MasterCtrlPowerBoardType_t &volValue)
{

    uint32_t cameraPowerAdc[8] = {0};
    uint32_t correctivePowerAdc = 0;
    uint32_t posPowerAdc = 0;

    for (size_t i = 0; i < 8; i++) {
        uint64_t addr = MASTER_CTRL_FPGA_POWER_REG_BASE + (i * 4);
        cameraPowerAdc[i] = DevmemRead(addr);
        usleep(1000);
    }

    usleep(1000);
    correctivePowerAdc = DevmemRead(MASTER_CTRL_FPGA_POWER_REG_CORRECTIVE);

    usleep(1000);
    posPowerAdc = DevmemRead(MASTER_CTRL_FPGA_POWER_REG_P0S);


    for (size_t i = 0; i < 8; i++) {
        volValue.camear_power_voltage[i] = (cameraPowerAdc[i] / 4095.0) * 5 * 3;
    }

    volValue.corrective_power_voltage = (correctivePowerAdc / 4095.0) * 5 * 3;
    volValue.pos_power_voltage = (posPowerAdc / 4095.0) * 5 * 3;

#if COMPUTE_DEVICE_CTRL_DEBUG_EN
    FWLOG_INFO("Get power voltage: (%.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f)V (%.2f %.2f)V", \
                volValue.camear_power_voltage[0], volValue.camear_power_voltage[1], volValue.camear_power_voltage[2], \
                volValue.camear_power_voltage[3], volValue.camear_power_voltage[4], volValue.camear_power_voltage[5], \
                volValue.camear_power_voltage[6], volValue.camear_power_voltage[7], volValue.corrective_power_voltage, \
                volValue.pos_power_voltage);
#endif
}


