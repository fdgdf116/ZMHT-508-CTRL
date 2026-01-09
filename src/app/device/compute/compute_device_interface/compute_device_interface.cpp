/**
 * @file    compute_device_interface.cpp
 * @brief   接口板设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#include "compute_device_interface.hpp"
#include "sensor_device_geosun.hpp"
#include <thread>
#include <chrono>
#include <cmath>
#include "thread.hpp"
#include "h_fpga.h"



/*common*/
static inline void fpga_write_u32(hardware::Duart* du, uint32_t addr, uint32_t v)
{
    du->Write_Reg(addr, v);
}

static inline void fpga_write_u16(hardware::Duart* du, uint32_t addr, uint16_t v)
{
    du->Write_Reg(addr, (uint32_t)v);
}

static inline void fpga_write_u8(hardware::Duart* du, uint32_t addr, uint8_t v)
{
    du->Write_Reg(addr, (uint32_t)v);
}

static inline void fpga_write_double(hardware::Duart* du, uint32_t addr_low, double d)
{
    uint64_t u = 0;
    std::memcpy(&u, &d, sizeof(d));
    uint32_t lo = (uint32_t)(u & 0xFFFFFFFFULL);
    uint32_t hi = (uint32_t)((u >> 32) & 0xFFFFFFFFULL);
    fpga_write_u32(du, addr_low + 0, lo);   // [31:0]
    fpga_write_u32(du, addr_low + 4, hi);   // [63:32]
}

/**
 * @brief 构造函数
 */
ComputeDeviceInterface::ComputeDeviceInterface(int index_, bool isvirtual_) : InterfaceThread_(nullptr),
                                                InterfaceThreadQuite_(true)
{
    manufacturer = "ZMVision Technology";
    model = "Interface Board";
    version = "";
    sn = "";
    status = DEVICE_STATUS_UNKNOW;
    index = index_;
    isvirtual = isvirtual_;
    posAssistDataTranEn = false;

    virtual_addr = hardware::MapAddrPhy2Vir(KBCALIBFILEADDR,FILESIZE);
    if (!virtual_addr) {
        FWLOG_ERROR("MapAddrPhy2Vir Kb file map failed!");
    }
    
    
    duartUnique_ = std::make_unique<hardware::Duart>(index, isvirtual);
    if (!duartUnique_) {
        FWLOG_ERROR("duartUnique_ make failed!");
    }

    duartInterface = std::make_unique<hardware::Duart>(index+1, isvirtual);
    if (!duartInterface) {
        FWLOG_ERROR("duartInterface make failed!");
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
            { INTERFACE_CMD_START_PHOTO,                &ComputeDeviceInterface::InterfaceStartPhoto },
            { INTERFACE_CMD_PHOTO_MODE_SELECT,          &ComputeDeviceInterface::InterfacePhotoModeSelect },
            { INTERFACE_CMD_PHOTO_CALIBE_ENABLE,        &ComputeDeviceInterface::InterfaceCalibEnable },

            { INTERFACE_CMD_PHOTO_FRAME_EXT_CTRL,       &ComputeDeviceInterface::InterfacePhotoFrameExt },
            { INTERFACE_CMD_PHOTO_FRAME_EXT_AI,         &ComputeDeviceInterface::InterfacePhotoFrameExt },

            { INTERFACE_CMD_TELEMETRY,                  &ComputeDeviceInterface::InterfaceGetTelemetry },

            { INTERFACE_CMD_PHOTO_TRIGGER_CYCLE_SELECT, &ComputeDeviceInterface::InterfacePhotoTriggerCycleSelect },
            { INTERFACE_CMD_PHOTO_TRIGGER_CYCLE_FIXED,  &ComputeDeviceInterface::InterfacePhotoTriggerCycleFixed },

            { INTERFACE_CMD_MES_WS_RAW_SEND,            &ComputeDeviceInterface::InterfaceMesWsRawSend },
            { INTERFACE_CMD_MES_GNSS_FORMAT_SEND,       &ComputeDeviceInterface::InterfaceMesGnssFormatSend },
            { INTERFACE_CMD_MES_POS_RES_SEND,           &ComputeDeviceInterface::InterfaceMesPosResSend },
            { INTERFACE_CMD_CAMERA_POWER_CTRL,          &ComputeDeviceInterface::InterfaceCameraPowerCtrl},
        };

        ret = duartUnique_->Init(COMPUTE_DEV_INTERFACE_BAUD);
        if (ret != 0) {
            FWLOG_ERROR("hardware::Duart Init failed!");
            ret = FW_ERROR;
            break;
        }

        ret = duartInterface->Init(COMPUTE_DEV_INTERFACE_BAUD);
        if (ret != 0) {
            FWLOG_ERROR("hardware::Duart (duartInterface) Init failed!");
            ret = FW_ERROR;
            break;
        }

        if (!SendKBcalib((void *)virtual_addr)) {
            FWLOG_WARN("Interface send kb calib file failed!");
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

        ret = duartInterface->Write_Reg(0x20, index);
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

            // 配置CameraLink寄存器，开始记录前将当前焦面板的所有通道配置使能
            for (int ch = 0; ch < 7; ch++) {
                // 焦面板3目前定义只有两路相机，通道3和通道6不设置
                if ((ch == 3 || ch == 6) && data.devId == DEVICE_ID_IF3_BOARD) {
                    continue;
                }

                fpga_write_u8(computeInterface->duartInterface.get(), ((0 + ch) * 0x400) + 0x0, 1);

                fpga_write_u32(computeInterface->duartInterface.get(), ((0 + ch) * 0x400) + 0x10, 1024);
            }

            computeInterface->InterfaceSelectPhoto(0);
            computeInterface->InterfaceCmdSend();
            usleep(20 * 1000);

            computeInterface->InterfaceSelectPhoto(1);
            computeInterface->InterfaceCmdSend();
            usleep(20 * 1000);

            computeInterface->InterfaceSelectPhoto(2);
            computeInterface->InterfaceCmdSend();

            /**< 开启辅助数据传输 */
            computeInterface->posAssistDataTranEn = true;

        } else {

            // 配置CameraLink寄存器，停止记录前将当前焦面板的所有通道配置失能
            for (int ch = 0; ch < 7; ch++) {
                // 焦面板3目前定义只有两路相机，通道3和通道6不设置
                if ((ch == 3 || ch == 6) && data.devId == DEVICE_ID_IF3_BOARD) {
                    continue;
                }

                fpga_write_u8(computeInterface->duartInterface.get(), ((0 + ch) * 0x400) + 0x0, 0);
            }

            /**< 关闭辅助数据传输 */
            computeInterface->posAssistDataTranEn = false;

        }



    } while (0);

}

/**
 * @brief 相机模式选择回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfacePhotoModeSelect(UpperDataProtocolType_t &data, void *userData)
{
    FWLOG_INFO("The InterfacePhotoModeSelect callback enter!");

    ComputeDeviceInterface *computeInterface = (ComputeDeviceInterface *)userData;
    uint8_t cmd = data.frame.at(8);
    do {    

        if (cmd == 0x01) {  // 01: 面阵图像
            fpga_write_u8(computeInterface->duartInterface.get(),0x30,0x02);

        } else if(cmd == 0x00){ // 00:TDI图像
            fpga_write_u8(computeInterface->duartInterface.get(),0x30,0x01);
        } else {
            FWLOG_ERROR("InterfacePhotoModeSelect unknow cmd value:%02x", cmd);
        }



    } while (0);
}

/**
 * @brief KB矫正使能回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfaceCalibEnable(UpperDataProtocolType_t &data, void *userData)
{
    FWLOG_INFO("The InterfaceCalibEnable callback enter!");
    
    ComputeDeviceInterface *computeInterface = (ComputeDeviceInterface *)userData;
    uint8_t cmd = data.frame.at(8);

    do {    

        if (cmd == 0x01) { // TDI矫正
            fpga_write_u8(computeInterface->duartInterface.get(), 0x34, 0x11);

        } else if (cmd == 0x02) { // KB矫正
            fpga_write_u8(computeInterface->duartInterface.get(), 0x34, 0x22);

        } else if(cmd == 0x00){ //关闭校正
            fpga_write_u8(computeInterface->duartInterface.get(), 0x34, 0x33);
        } else {
            FWLOG_ERROR("InterfaceKbCalibEnable unknow cmd value:%02x", cmd);
        }

    } while (0);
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
    ComputeDeviceInterface *computeInterface = (ComputeDeviceInterface *)userData;

    uint8_t frameExtRatio = data.frame.at(8);
    uint8_t frameChMask = data.frame.at(9);
    InterfaceFrameExtType_t param = {};

    std::vector<int> frameExtChNum;

    int ret = FW_SUCCESS;

    do {

        ret = computeInterface->GetFrameExtParamWithRatio((InterfaceFrameExtType_e)frameExtRatio, param);
        if (ret != FW_SUCCESS) {
            FWLOG_ERROR("Get frame ext param failed!");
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
            break;
        }

        for (size_t i = 0; i < frameExtChNum.size(); i++) {

            uint32_t channelBaseAddr = (frameExtChNum.at(i) + 1) * 0x400;

            // 抽帧使能
            if (frameExtRatio == INTERFACE_FRAME_EXT_0) {
                fpga_write_u8(computeInterface->duartInterface.get(), channelBaseAddr + 0x04, 0);
            } else {
                fpga_write_u8(computeInterface->duartInterface.get(), channelBaseAddr + 0x04, 1);
            }

            // 帧掩码
            fpga_write_u32(computeInterface->duartInterface.get(), channelBaseAddr + 0x08, param.PlFrameMask);

            // 掩码计算值
            fpga_write_u32(computeInterface->duartInterface.get(), channelBaseAddr + 0x0C, param.PlMaskClc);
        }

    } while (0);
}



/**
 * @brief 接口板遥测获取回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfaceGetTelemetry(UpperDataProtocolType_t &data, void *userData)
{
    FWLOG_INFO("The InterfaceGetTelemetry callback enter!");
    ComputeDeviceInterface *computeInterface = (ComputeDeviceInterface *)userData;


    
}


/**
 * @brief 外触发行周期选择回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfacePhotoTriggerCycleSelect(UpperDataProtocolType_t &data, void *userData)
{
    FWLOG_INFO("The InterfacePhotoTriggerCycleSelect callback enter!");

    ComputeDeviceInterface *computeInterface = (ComputeDeviceInterface *)userData;
    uint8_t cmd = data.frame.at(8);
    do {    

        if (cmd == 0x00) {  // 00: 自行推算
            fpga_write_u8(computeInterface->duartInterface.get(), 0x14, 0);

        } else if(cmd == 0x01){ // 固定参数上传
            fpga_write_u8(computeInterface->duartInterface.get(), 0x14, 1);
        } else {
            FWLOG_ERROR("InterfacePhotoTriggerCycleSelect unknow cmd value:%02x", cmd);
        }

    } while (0);

}

/**
 * @brief 外触发行周期固定参数回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfacePhotoTriggerCycleFixed(UpperDataProtocolType_t &data, void *userData)
{
    FWLOG_INFO("The InterfacePhotoTriggerCycleFixed callback enter!");

    ComputeDeviceInterface *computeInterface = (ComputeDeviceInterface *)userData;

    uint8_t cmd = data.frame.at(8);
   
    fpga_write_u8(computeInterface->duartInterface.get(), 0x1C, cmd);

}

/**
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfaceMesWsRawSend(UpperDataProtocolType_t &data, void *userData)
{
    ComputeDeviceInterface *computeInterface = (ComputeDeviceInterface *)userData;
    if (!computeInterface || !computeInterface->duartInterface) return;

    if (data.frame.size() < sizeof(GeosunWsRawNeedDataType_t)) {
        FWLOG_ERROR("InterfaceMesWsRawSend frame too small: %zu", data.frame.size());
        return;
    }

    if (!computeInterface->posAssistDataTranEn) {
        // 辅助数据传输未使能，直接退出
        return ;
    }

    GeosunWsRawNeedDataType_t Wsdata{};
    std::memcpy(&Wsdata, data.frame.data(), sizeof(Wsdata));

#if COMPUTE_DEVICE_INTERFACE_DEBUG_EN
    FWLOG_INFO("InterfaceMesWsRawSend: %d-%d-%d %d:%d:%d", Wsdata.year, Wsdata.mon, Wsdata.day, Wsdata.hour, Wsdata.min, Wsdata.ms);
#endif

    // 写 FPGA 时间寄存器
    fpga_write_u16(computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0x00, Wsdata.year); // u2Year
    fpga_write_u8 (computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0x04, Wsdata.mon);  // u1Mon
    fpga_write_u8 (computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0x08, Wsdata.day);  // u1Day
    fpga_write_u8 (computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0x0C, Wsdata.hour); // u1Hour
    fpga_write_u8 (computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0x10, Wsdata.min);  // u1Min
    fpga_write_u16(computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0x14, Wsdata.ms);   // u2Ms
}

/**
 * @brief Gnss辅助数据发送回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfaceMesGnssFormatSend(UpperDataProtocolType_t &data, void *userData)
{
    ComputeDeviceInterface *computeInterface = (ComputeDeviceInterface *)userData;
    if (!computeInterface || !computeInterface->duartInterface) return;

    if (data.frame.size() < sizeof(GensunGnssFormatNeedDataType_t)) {
        FWLOG_ERROR("InterfaceMesGnssFormatSend frame too small: %zu", data.frame.size());
        return;
    }

    if (!computeInterface->posAssistDataTranEn) {
        // 辅助数据传输未使能，直接退出
        return ;
    }

    GensunGnssFormatNeedDataType_t Gnssdata{};
    std::memcpy(&Gnssdata, data.frame.data(), sizeof(Gnssdata));


#if COMPUTE_DEVICE_INTERFACE_DEBUG_EN
    FWLOG_INFO("InterfaceMesGnssFormatSend:");
    FWLOG_INFO("BLH      [%.6f %.6f %.6f]", Gnssdata.BLH[0], Gnssdata.BLH[1], Gnssdata.BLH[2]);
    FWLOG_INFO("deltaENH [%.6f %.6f %.6f]", Gnssdata.deltaENH[0], Gnssdata.deltaENH[1], Gnssdata.deltaENH[2]);
    FWLOG_INFO("VENH     [%.6f %.6f %.6f]", Gnssdata.VENH[0], Gnssdata.VENH[1], Gnssdata.VENH[2]);
    FWLOG_INFO("deltaVENH[%.6f %.6f %.6f]", Gnssdata.deltaVENH[0], Gnssdata.deltaVENH[1], Gnssdata.deltaVENH[2]);
    FWLOG_INFO("quality  [%d]", Gnssdata.quality);
#endif

    // BLH
    fpga_write_double(computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0x18, Gnssdata.BLH[0]);
    fpga_write_double(computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0x20, Gnssdata.BLH[1]);
    fpga_write_double(computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0x28, Gnssdata.BLH[2]);

    // deltaENH
    fpga_write_double(computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0x30, Gnssdata.deltaENH[0]);
    fpga_write_double(computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0x38, Gnssdata.deltaENH[1]);
    fpga_write_double(computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0x40, Gnssdata.deltaENH[2]);

    // VENH
    fpga_write_double(computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0x48, Gnssdata.VENH[0]);
    fpga_write_double(computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0x54, Gnssdata.VENH[1]);
    fpga_write_double(computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0x5C, Gnssdata.VENH[2]);

    // deltaVENH
    fpga_write_double(computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0x64, Gnssdata.deltaVENH[0]);
    fpga_write_double(computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0x6C, Gnssdata.deltaVENH[1]);
    fpga_write_double(computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0x74, Gnssdata.deltaVENH[2]);

    // quality
    fpga_write_u32(computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0x7C, Gnssdata.quality);
}
/**
 * @brief Pos辅助数据发送回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfaceMesPosResSend(UpperDataProtocolType_t &data, void *userData)
{
    ComputeDeviceInterface *computeInterface = (ComputeDeviceInterface *)userData;
    if (!computeInterface || !computeInterface->duartInterface) return;

    if (data.frame.size() < sizeof(GeosunPosResultNeedDataType_t)) {
        FWLOG_ERROR("InterfaceMesPosResSend frame too small: %zu", data.frame.size());
        return;
    }

    if (!computeInterface->posAssistDataTranEn) {
        // 辅助数据传输未使能，直接退出
        return ;
    }

    GeosunPosResultNeedDataType_t Posdata{};
    std::memcpy(&Posdata, data.frame.data(), sizeof(Posdata));

#if COMPUTE_DEVICE_INTERFACE_DEBUG_EN
    FWLOG_INFO("InterfaceMesPosResSend:");
    FWLOG_INFO("LLH      [%.6f %.6f %.6f]", Posdata.Longitude, Posdata.Latitude, Posdata.Height);
    FWLOG_INFO("DeltaENH [%.6f %.6f %.6f]", Posdata.DeltaENH[0], Posdata.DeltaENH[1], Posdata.DeltaENH[2]);
    FWLOG_INFO("PRY      [%.6f %.6f %.6f]", Posdata.Pitch, Posdata.Roll, Posdata.Yaw);
#endif

    // Lon/Lat/H
    fpga_write_double(computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0x80, Posdata.Longitude); // f8Longitude
    fpga_write_double(computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0x88, Posdata.Latitude);  // f8Latitude
    fpga_write_double(computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0x90, Posdata.Height);    // f8Height

    // 位置标准差
    fpga_write_double(computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0x98, Posdata.DeltaENH[0]);
    fpga_write_double(computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0xA0, Posdata.DeltaENH[1]);
    fpga_write_double(computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0xAC, Posdata.DeltaENH[2]);

    // 姿态角 Pitch/Roll/Yaw
    fpga_write_double(computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0xB4, Posdata.Pitch); // f8Pitch
    fpga_write_double(computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0xBC, Posdata.Roll);  // f8Roll
    fpga_write_double(computeInterface->duartInterface.get(), POS_DATA_BASE_ADDR + 0xC4, Posdata.Yaw);   // f8Yaw
}



/**
 * @brief 相机电源控制回调
 * @param [in] data: 协议数据
 */
void ComputeDeviceInterface::InterfaceCameraPowerCtrl(UpperDataProtocolType_t &data, void *userData)
{
    ComputeDeviceInterface *computeInterface = (ComputeDeviceInterface *)userData;
    uint8_t cmd = data.frame.at(8);

    if (cmd == 0xFF) {
        fpga_write_u8(computeInterface->duartInterface.get(), 0x38, 0xFF);
    } else if(cmd == 0x00){
        fpga_write_u8(computeInterface->duartInterface.get(), 0x38, 0x00);
    } else {
        FWLOG_ERROR("InterfaceCameraPowerCtrl unknow cmd value:%02X", cmd);
    }
}


bool ComputeDeviceInterface::SendKBcalib(void* dst){
    FILE* fp = std::fopen(KB_CALIB_FILE_PATH, "rb");
    if (!fp) {
        std::perror("fopen");
        return false;
    }

    // 获取文件大小
    struct stat st {};
    if (stat(KB_CALIB_FILE_PATH, &st) != 0) {
        std::perror("stat");
        std::fclose(fp);
        return false;
    }
    size_t file_size = (size_t)st.st_size;


    // 直接读到目标地址
    size_t n = std::fread(dst, 1, file_size, fp);
    if (n != file_size) {
        std::perror("fread");
        std::fclose(fp);
        return false;
    }

    std::fclose(fp);
    return true;
}