/**
 * @file    compute_device_ctrl.hpp
 * @brief   主控板设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#ifndef COMPUTE_DEVICE_CTRL_HPP_
#define COMPUTE_DEVICE_CTRL_HPP_

#include "compute_device.hpp"

#include "app_config.h"
#include "block_queue.hpp"
#include "h_sgdma.h"
#include "m_ringbuf.h"
#include "zynq_gpio_ctrl.hpp"


#include <map>
#include <functional>
#include <thread>

#define COMPUTE_DEVICE_CTRL_DEBUG_EN                      (0)     /**<主控板调试打印开关 */

#define MASTER_CTRL_PRO_DATA_QUEUE_SIZE                   (10)    /**< 主控协议数据处理队列深度 */     
#define MASTER_CTRL_PRO_POS_DATA_QUEUE_SIZE               (3 * 1024)   /**< 主控协议pos数据处理队列深度 */


#define MASTER_CTRL_DMA_BASE                              (0x0400000000)            /**< DMA缓冲区物理地址基地址 */
#define MASTER_CTRL_DMA0_BUF_ADDR                         (0 * 500 * 1024 * 1024)   /**< DMA0缓冲区偏移 */
#define MASTER_CTRL_DMA1_BUF_ADDR                         (1 * 500 * 1024  *1024)   /**< DMA1缓冲区偏移 */
#define MASTER_CTRL_DMA2_BUF_ADDR                         (2 * 500 * 1024  *1024)   /**< DMA2缓冲区偏移 */

#define MASTER_CTRL_DMA0_BUF_SIZE                         (400 * 1024 * 1024)        /**< DMA缓冲区大小 */
#define MASTER_CTRL_DMA1_BUF_SIZE                         (400 * 1024 * 1024)
#define MASTER_CTRL_DMA2_BUF_SIZE                         (400 * 1024 * 1024)

#define MASTER_CTRL_DMA_UNIT_SIZE                         (0x400000)                /**< DMA ringbuf块大小 */

#define MASTER_CTRL_FPGA_REG_BASE                         (0xA0010000)              /**< 主控板FPGA系统控制寄存器基地址 */
#define MASTER_CTRL_FPGA_REG_SPI_EN                       (MASTER_CTRL_FPGA_REG_BASE + ((0x56) * 4))    /**< 主控板电源SPI使能寄存器地址 */
#define MASTER_CTRL_FPGA_REG_SPI_RSTN                     (MASTER_CTRL_FPGA_REG_BASE + ((0x57) * 4))    /**< 主控板电源SPI复位寄存器地址 */
#define MASTER_CTRL_FPGA_REG_PPS_RSTN                     (MASTER_CTRL_FPGA_REG_BASE + ((0x60) * 4))    /**< 主控板PPS复位寄存器地址 */
#define MASTER_CTRL_FPGA_REG_PPS_N_CYC                    (MASTER_CTRL_FPGA_REG_BASE + ((0x61) * 4))    /**< 主控板PPS脉冲宽度寄存器地址 */
#define MASTER_CTRL_FPGA_REG_PPS_CYC                      (MASTER_CTRL_FPGA_REG_BASE + ((0x62) * 4))    /**< 主控板PPS脉冲周期寄存器地址 */
#define MASTER_CTRL_FPGA_REG_PPS_FLAG                     (MASTER_CTRL_FPGA_REG_BASE + ((0x63) * 4))    /**< 主控板PPS参数设置标志寄存器地址 */
#define MASTER_CTRL_FPGA_REG_PPS_EN                       (MASTER_CTRL_FPGA_REG_BASE + ((0x64) * 4))    /**< 主控板PPS脉冲使能寄存器地址 */
#define MASTER_CTRL_FPGA_REG_VERSION                      (MASTER_CTRL_FPGA_REG_BASE + ((0x81) * 4))    /**< 主控板版本号寄存器地址 */


#define MASTER_CTRL_FPGA_POWER_REG_BASE                   (0x0500000000)            /**< 主控板FPGA电源寄存器基地址 */
#define MASTER_CTRL_FPGA_POWER_REG_CAMERA_1               (MASTER_CTRL_FPGA_POWER_REG_BASE + ((0x00) * 4))  /**< 主控板相机1电源ADC地址 */
#define MASTER_CTRL_FPGA_POWER_REG_CAMERA_2               (MASTER_CTRL_FPGA_POWER_REG_BASE + ((0x01) * 4))  /**< 主控板相机2电源ADC地址 */
#define MASTER_CTRL_FPGA_POWER_REG_CAMERA_3               (MASTER_CTRL_FPGA_POWER_REG_BASE + ((0x02) * 4))  /**< 主控板相机3电源ADC地址 */
#define MASTER_CTRL_FPGA_POWER_REG_CAMERA_4               (MASTER_CTRL_FPGA_POWER_REG_BASE + ((0x03) * 4))  /**< 主控板相机4电源ADC地址 */
#define MASTER_CTRL_FPGA_POWER_REG_CAMERA_5               (MASTER_CTRL_FPGA_POWER_REG_BASE + ((0x04) * 4))  /**< 主控板相机5电源ADC地址 */
#define MASTER_CTRL_FPGA_POWER_REG_CAMERA_6               (MASTER_CTRL_FPGA_POWER_REG_BASE + ((0x05) * 4))  /**< 主控板相机6电源ADC地址 */
#define MASTER_CTRL_FPGA_POWER_REG_CAMERA_7               (MASTER_CTRL_FPGA_POWER_REG_BASE + ((0x06) * 4))  /**< 主控板相机7电源ADC地址 */
#define MASTER_CTRL_FPGA_POWER_REG_CAMERA_8               (MASTER_CTRL_FPGA_POWER_REG_BASE + ((0x07) * 4))  /**< 主控板相机8电源ADC地址 */
#define MASTER_CTRL_FPGA_POWER_REG_CORRECTIVE             (MASTER_CTRL_FPGA_POWER_REG_BASE + ((0x08) * 4))  /**< 主控板矫正仪电源ADC地址 */
#define MASTER_CTRL_FPGA_POWER_REG_P0S                    (MASTER_CTRL_FPGA_POWER_REG_BASE + ((0x09) * 4))  /**< 主控板POS电源ADC地址 */


#define EXT_TRIGGER_CYCLE_PARAM_MIN                       (800)            /**< 外触发周期参数最小值，单位us */
#define EXT_TRIGGER_CYCLE_PARAM_MAX                       (40 * 1000000)   /**< 外触发周期参数最大值，单位us */
#define EXT_TRIGGER_N_CYCLE_PARAM_MIN                     (2)              /**< 外触发脉冲宽度最小值，单位us */


typedef std::function<void(UpperDataProtocolType_t &, void*)> MasterCtrlCallback;  /**< 主控命令处理回调函数 */

/**
 * @brief 主控板遥测数据结构体
 */
typedef struct MasterCtrlTelemetryType_t {
    uint8_t crc_status;                     /**< 遥测校验 */
    uint8_t photo_power_status;             /**< 相机上下电状态 */
    uint8_t save_power_status;              /**< 存储板上下电状态 */
    uint8_t interface1_status;              /**< 接口板1上下电状态 */
    uint8_t interface2_status;              /**< 接口板2上下电状态 */
    uint8_t interface3_status;              /**< 接口板3上下电状态 */
    uint8_t ai_status;                      /**< AI板上下电状态 */ 
    uint8_t save_temperature_status;        /**< 存储板温度状态，0正常，1异常 */
    uint8_t fan_speed;                      /**< 风扇转速 */
    uint32_t power_12v_value;               /**< 电源12V电压值, 单位0.1V */
    char fw_version[8];                     /**< 固件版本号 */
    char fpga_version[8];                   /**< FPGA版本号 */
}MasterCtrlTelemetryType_t;

/**
 * @brief 主控板GPIO控制表
 */
typedef struct MasterCtrlGpioCtrlListType_t {

    std::unique_ptr<ZynqGpioCtrl>  save_power;          /**< 存储板电源 */
    std::unique_ptr<ZynqGpioCtrl>  interface1_power;    /**< 接口板1电源 */
    std::unique_ptr<ZynqGpioCtrl>  interface2_power;    /**< 接口板2电源 */
    std::unique_ptr<ZynqGpioCtrl>  interface3_power;    /**< 接口板3电源 */
    std::unique_ptr<ZynqGpioCtrl>  ai_power;            /**< AI板电源 */

    std::unique_ptr<ZynqGpioCtrl>  camera1_power;       /**< 相机1电源 */
    std::unique_ptr<ZynqGpioCtrl>  camera2_power;       /**< 相机2电源 */
    std::unique_ptr<ZynqGpioCtrl>  camera3_power;       /**< 相机3电源 */
    std::unique_ptr<ZynqGpioCtrl>  camera4_power;       /**< 相机4电源 */
    std::unique_ptr<ZynqGpioCtrl>  camera5_power;       /**< 相机5电源 */
    std::unique_ptr<ZynqGpioCtrl>  camera6_power;       /**< 相机6电源 */
    std::unique_ptr<ZynqGpioCtrl>  camera7_power;       /**< 相机7电源 */
    std::unique_ptr<ZynqGpioCtrl>  camera8_power;       /**< 相机8电源 */

    std::unique_ptr<ZynqGpioCtrl>  corrective_dev_power;    /**< 矫正仪器电源 */        
    std::unique_ptr<ZynqGpioCtrl>  pos_power;               /**< POS电源 */

    std::unique_ptr<ZynqGpioCtrl>  adc_power;               /**< ADC芯片电源 */

}MasterCtrlGpioCtrlListType_t;

/**
 * @brief 主控板DMA结构体
 */
typedef struct MasterCtrlDmaTpye_t {
    std::unique_ptr<hardware::Sgdma>    dmaHandle;      /**< sgdma句柄 */
    std::unique_ptr<mode::FpgaBuf>      recvRingBuf;    /**< 环形缓冲区句柄 */

    unsigned long ps_phyaddr;                           /**< 缓冲区物理地址 */
    unsigned long ddr_size;                             /**< 缓冲区大小 */
    int unit_size;                                      /**< 缓冲区分块大小 */
    int *virtual_addr = NULL;                           /**< 缓冲区虚拟地址 */
}MasterCtrlDmaTpye_t;

/**
 * @brief 主控板电源电压结构体
 */
typedef struct MasterCtrlPowerBoardType_t {
    float camear_power_voltage[8];                      /**< 8路相机电源电压 */
    float corrective_power_voltage;                     /**< 矫正仪电源电压 */
    float pos_power_voltage;                            /**< POS电源电压 */
} MasterCtrlPowerBoardType_t;


/**
 * @brief 主控板压缩下传状态枚举
 */
typedef enum MasterCtrlCompressDownStatusType_e {
    MASTER_CTRL_CD_STATUS_IDLE = 0,                     /**< 空闲 */
    MASTER_CTRL_CD_STATUS_INTERFACE1,                   /**< 接口板1开启下传 */
    MASTER_CTRL_CD_STATUS_INTERFACE2,                   /**< 接口板2开启下传 */
    MASTER_CTRL_CD_STATUS_INTERFACE3,                   /**< 接口板3开启下传 */
    MASTER_CTRL_CD_STATUS_STOP,                         /**< 停止下传 */
}MasterCtrlCompressDownStatusType_e;

/**
 * @brief 主控板风扇转速等级枚举
 */
typedef enum MasterCtrlFanSpeedLevelType_e {
    MASTER_CTRL_FAN_SPEED_LEVEL_0   = 0,                  /**< 转速百分之0 */
    MASTER_CTRL_FAN_SPEED_LEVEL_30  = 1,                  /**< 转速百分之30 */
    MASTER_CTRL_FAN_SPEED_LEVEL_50  = 2,                  /**< 转速百分之50 */
    MASTER_CTRL_FAN_SPEED_LEVEL_80  = 3,                  /**< 转速百分之80 */
    MASTER_CTRL_FAN_SPEED_LEVEL_100 = 4,                  /**< 转速百分之100 */
}MasterCtrlFanSpeedLevelType_e;

class ComputeDeviceCtrl : public ComputeDevice {
public:
    /**
     * @brief 构造函数
     */
    ComputeDeviceCtrl();

    /**
     * @brief 析构函数
     */
    ~ComputeDeviceCtrl();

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


    /**
     * @brief 写入协议POS数据
     * @param [in] data: 协议数据
     * @return 参考app_config.h错误码定义
     */
    int SetProtocolDataPos(UpperDataProtocolType_t &data);

private:

    /**
     * @brief 主控板线程
     */
    void MasterCtrlThread(void);


    /**
     * @brief 主控板POS数据线程
     */
    void MasterCtrlPosThread(void);

    /**
     * @brief 主控板DMA0接收线程
     */
    void MasterCtrlDma0RecvThread(void);


    /**
     * @brief 主控板DMA1接收线程
     */
    void MasterCtrlDma1RecvThread(void);


    /**
     * @brief 主控板DMA2接收线程
     */
    void MasterCtrlDma2RecvThread(void);


    /**
     * @brief 主控板单个GPIO初始化辅助函数
     * @param [in] info: GPIO信息结构体
     * @param [out] gpio_ptr: GPIO控制对象的unique_ptr引用
     * @return 参考app_config.h错误码定义
     */
    int MasterCtrlZynqGpioInit(ZynqGpioCtrlInfoType_t &info, 
                                std::unique_ptr<ZynqGpioCtrl> &gpio_ptr);

    /**
     * @brief 主控板GPIO初始化
     * @return 参考app_config.h错误码定义
     */
    int MasterCtrlGpioInit(void);

    /**
     * @brief 接口板复位
     * @note 接口板上下电C2C会断开,需要重新复位接口板
     * @param [in] interfaceId: 接口板ID, 0-2
     * @return 参考app_config.h错误码定义
     */
    int MasterCtrlResetInterfaceBoard(int interfaceId);


    /**
     * @brief 主控板风扇控制
     * @param [in] speedLevel: 风扇转速等级，参考MasterCtrlFanSpeedLevelType_e枚举
     * @return 参考app_config.h错误码定义
     */
    int MasterCtrlFanCtrl(MasterCtrlFanSpeedLevelType_e speedLevel);

    /**
     * @brief 电源控制回调
     * @param [in] data: 协议数据
     */
    static void MasterCtrlPower(UpperDataProtocolType_t &data, void *userData);

    /**
     * @brief 风扇转速控制回调
     * @param [in] data: 协议数据
     */
    static void MasterCtrlFanSpeed(UpperDataProtocolType_t &data, void *userData);

    /**
     * @brief 压缩下穿回调
     * @param [in] data: 协议数据
     */
    static void MasterCtrlCompressDown(UpperDataProtocolType_t &data, void *userData);


    /**
     * @brief 设置相机曝光时间回调
     * @param [in] data: 协议数据
     */
    static void MasterCtrlSetCameraExp(UpperDataProtocolType_t &data, void *userData);

    /**
     * @brief 设置相机测试模式回调
     * @param [in] data: 协议数据
     */
    static void MasterCtrlSetCameraDebugMode(UpperDataProtocolType_t &data, void *userData);

    /**
     * @brief 设置相机触发模式回调
     * @param [in] data: 协议数据
     */
    static void MasterCtrlSetCameraSemMode(UpperDataProtocolType_t &data, void *userData);

    /**
     * @brief 获取遥测回调
     * @param [in] data: 协议数据
     */
    static void MasterCtrlGetTelemetry(UpperDataProtocolType_t &data, void *userData);

    /**
     * @brief 获取相机遥测回调
     * @param [in] data: 协议数据
     */
    static void MasterCtrlGetTelemetryCamera(UpperDataProtocolType_t &data, void *userData);

    
    /**
     * @brief 存储板温度异常回调
     * @param [in] data: 协议数据
     */
    static void MasterCtrlSaveTemperatureAbnormal(UpperDataProtocolType_t &data, void *userData);

    /**
     * @brief 外触发周期选择回调
     * @param [in] data: 协议数据
     */
    static void MasterCtrlExtTriggerCycleSelect(UpperDataProtocolType_t &data, void *userData);

    /**
     * @brief 外触发周期参数设置回调
     * @param [in] data: 协议数据
     */
    static void MasterCtrlExtTriggerCycleSetParam(UpperDataProtocolType_t &data, void *userData);

    /**
     * @brief 外触发启动设置回调
     * @param [in] data: 协议数据
     */
    static void MasterCtrlExtTriggerStart(UpperDataProtocolType_t &data, void *userData);
    


    /**
     * @brief POS-GNSS数据发送回调
     * @param [in] data: 协议数据
     */
    static void MasterCtrlPosGnssSend(UpperDataProtocolType_t &data, void *userData);

    
    static int GetRegistersInPath(const std::string xmlPath, const std::string& base_path);

    /**
     * @brief 设置FPGA寄存器 初始化DMA 
     */
    void SetDmaInitFpgaReg();

    /**
     * @brief 设置FPGA寄存器 启动DMA传输
     */
    void SetDmaStartFpgaReg();

    /**
     * @brief 设置FPGA寄存器 停止DMA传输
     */
    void SetDmaStopFpgaReg();

    /**
     * @brief 设置FPGA寄存器 外触发复位
     */
    void SetExtTriggerResetFpgaReg();

    /**
     * @brief 设置FPGA寄存器 ADC电源Spi复位
     */
    void SetPowerAdcSpiResetFpgaReg();

    
    /**
     * @brief 设置FPGA寄存器 外触发参数
     * @param [in] ppsCyc: 外触发脉冲周期
     * @param [in] ppsNCyc: 外触发脉冲宽度
     */
    void SetExtTriggerParamFpgaReg(uint32_t ppsCyc, uint32_t ppsNCyc);

    /**
     * @brief 获取电源板电压
     * @param [out] volValue: 获取的电压值
     */
    void GetPowerBoardVoltage(MasterCtrlPowerBoardType_t &volValue);

private:

    std::thread *MasterCtrlThread_;        /**< 主控板线程句柄 */
    std::atomic<bool> MasterCtrlThreadQuite_;           /**< 主控板线程退出标志 */

    std::thread *MasterCtrlPosThread_;                      /**< 主控板POS数据线程句柄 */
    std::atomic<bool> MasterCtrlPosThreadQuite_;            /**< 主控板POS数据线程退出标志 */

    std::thread *MasterCtrlDma0RecvThread_;                 /**< 主控板DMA0接收线程句柄 */ 
    std::atomic<bool> MasterCtrlDma0RecvThreadQuite_;       /**< 主控板DMA0接收线程退出标志 */

    std::thread *MasterCtrlDma1RecvThread_;                 /**< 主控板DMA1接收线程句柄 */ 
    std::atomic<bool> MasterCtrlDma1RecvThreadQuite_;       /**< 主控板DMA1接收线程退出标志 */

    std::thread *MasterCtrlDma2RecvThread_;                 /**< 主控板DMA2接收线程句柄 */ 
    std::atomic<bool> MasterCtrlDma2RecvThreadQuite_;       /**< 主控板DMA2接收线程退出标志 */

    MasterCtrlTelemetryType_t telemetryData;    /**< 主控板遥测数据 */

    std::unique_ptr<BlockQueue<UpperDataProtocolType_t>>    dataQueue_;   /**< 协议数据投递队列 */
    std::unique_ptr<BlockQueue<UpperDataProtocolType_t>>    posQueue_;    /**< 协议POS数据投递队列 */

    std::map<MasterCtrlCMDIdType_e, MasterCtrlCallback> masterCtrlMap_; /**< 主控回调函数表 */
    std::map<MasterCtrlPosDataIdType_e, MasterCtrlCallback> masterCtrlPosMap_; /**< 主控POS数据回调函数表 */


    MasterCtrlDmaTpye_t masterCtrlDma0_;
    MasterCtrlDmaTpye_t masterCtrlDma1_;
    MasterCtrlDmaTpye_t masterCtrlDma2_;

    std::atomic<bool> compressDownEn_;    /**< 压缩下传使能 */

    MasterCtrlGpioCtrlListType_t masterCtrlGpioList_;   /**< 主控板GPIO控制表 */       
    
    MasterCtrlCompressDownStatusType_e compressDownStatus;  /**< 压缩下传状态 */

};

#endif