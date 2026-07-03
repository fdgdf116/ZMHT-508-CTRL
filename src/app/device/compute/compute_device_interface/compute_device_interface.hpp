/**
 * @file    compute_device_interface.hpp
 * @brief   接口板设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#ifndef COMPUTE_DEVICE_INTERFACE_HPP_
#define COMPUTE_DEVICE_INTERFACE_HPP_

#include "compute_device.hpp"

#include "app_config.h"
#include "duart.h"
#include "block_queue.hpp"

#include <thread>
#include <map>
#include <functional>
#include <atomic>

#define COMPUTE_DEVICE_INTERFACE_DEBUG_EN                       (0)         /**< 接口板调试打印开关 */

#define COMPUTE_DEVICE_INTERFACE_KB_TURN_EN                     (1)         /**< 接口板KB参数传输使能，KB参数传输比较耗时，调试时可以把这个关闭*/

#define COMPUTE_DEV_INTERFACE_BAUD                              (115200)    /**< 接口板设备串口波特率 */

#define INTERFACE_PRO_DATA_QUEUE_SIZE                           (100)        /**< 焦面协议数据处理队列深度 */    
#define INTERFACE_PRO_POS_DATA_QUEUE_SIZE                       (3 * 1024)   /**< 焦面协议pos数据处理队列深度 */

#define INTERFACE_1_BASE_ADDR                                   (0x1000000000)  /**< 接口板1 C2C基地址 */
#define INTERFACE_2_BASE_ADDR                                   (0x1100000000)  /**< 接口板2 C2C基地址 */
#define INTERFACE_3_BASE_ADDR                                   (0x1200000000)  /**< 接口板3 C2C基地址 */

#define POS_DATA_BASE_ADDR                                      (0xB0000000)    /**< pos辅助数据上传基地址 */
#define POS_DATA_BASE_SIZE                                      (0x10000)       /**< pos辅助数据上传空间大小 */

#define SYSTEM_CTRL_BASE_ADDR                                   (0xA0000000)    /**< 系统控制命令基地址 */
#define SYSTEM_CTRL_BASE_SIZE                                   (0x10000)       /**< 系统控制命令空间大小 */

#define KB_CALIB_1_BASE_ADDR                                    (0x00000000)    /**< 相机1 KB文件 基地址 */
#define KB_CALIB_1_BASE_SIZE                                    (0x10000000)    /**< 相机1 KB文件 空间大小 256M */

#define KB_CALIB_2_BASE_ADDR                                    (0x10000000)    /**< 相机2 KB文件 基地址 */
#define KB_CALIB_2_BASE_SIZE                                    (0x10000000)    /**< 相机2 KB文件 空间大小 256M */

#define KB_CALIB_3_BASE_ADDR                                    (0x40000000)    /**< 相机3 KB文件 基地址 */
#define KB_CALIB_3_BASE_SIZE                                    (0x10000000)    /**< 相机3 KB文件 空间大小 256M */


#define KB_CALIB_FILE_SIZE                                      (0xE4E1C00)    /**< KB参数文件大小 */


typedef std::function<void(UpperDataProtocolType_t &, void*)> InterfaceCallback;  /**< 接口板命令处理回调函数 */

/**
 * @brief 接口板图像模式
 */
typedef enum InterfaceImageModeType_t {
    INTERFACE_IMAGE_MATRIX_MODE = 0,            /**< 面阵模式 */
    INTERFACE_IMAGE_TDI_35_MODE = 1,            /**< TDI-35行模式 */
    INTERFACE_IMAGE_TDI_64_MODE = 2,            /**< TDI-64行模式 */
} InterfaceImageModeType_t;

/**
 * @brief 接口板抽帧比例枚举
 */
typedef enum InterfaceFrameExtType_e {
    INTERFACE_FRAME_EXT_0 = 0,      /**< 不抽帧 */
    INTERFACE_FRAME_EXT_2 = 1,      /**< 2倍抽帧 */
    INTERFACE_FRAME_EXT_4 = 2,      /**< 4倍抽帧 */
    INTERFACE_FRAME_EXT_8 = 3,      /**< 8倍抽帧 */
    INTERFACE_FRAME_EXT_16 = 4,     /**< 16倍抽帧 */
    INTERFACE_FRAME_EXT_32 = 5,     /**< 32倍抽帧 */
} InterfaceFrameExtType_e;

/**
 * @brief 接口板抽帧比例结构体
 */
typedef struct InterfaceFrameExtType_t {
    InterfaceFrameExtType_e ratio;  /**< 抽帧比 */
    uint8_t PlFrameMask;            /**< 帧掩码 */
    uint8_t PlMaskClc;              /**< 掩码计算值 */
}InterfaceFrameExtType_t;


class ComputeDeviceInterface : public ComputeDevice {
public:
    /**
     * @brief 构造函数
     */
    ComputeDeviceInterface(int index_, bool isvirtual_, int interfaceId);

    /**
     * @brief 析构函数
     */
    ~ComputeDeviceInterface();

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
     * @brief KB文件传输
     * @return 参考app_config.h错误码定义
     */
    int InterfaceKbFileTrans(void);

    /**
     * @brief 接口板线程
     */
    void InterfaceThread(void);

    /**
     * @brief 接口板POS数据处理线程
     */
    void InterfacePosThread(void);

    /**
     * @brief 选择相机
     * @param [in] index: 相机编号 0-2
     * @return 参考app_config.h错误码定义
     */
    int InterfaceSelectPhoto(int index);

    /**
     * @brief 命令发送
     * @param [in] cmd: 存放命令字符串的指针数组
     * @param [in] size: 数组大小
     * @return 参考app_config.h错误码定义
     */
    int InterfaceCmdSend(const char *cmd[], size_t size);

    /**
     * @brief 获取相机触发模式命令发送
     * @param [out] triggerMode: 参考CameraTriggerModeType_e枚举定义
     * @return 参考app_config.h错误码定义
     */
    int InterfaceCmdSendGetTriggerMode(int &triggerMode);

    /**
     * @brief 获取相机曝光时间命令发送
     * @param [out] expTime: 曝光时间，单位us
     * @return 参考app_config.h错误码定义
     */
    int InterfaceCmdSendGetExpTime(int &expTime);

    /**
     * @brief 获取相机图像工作模式命令发送
     * @param [out] workMode: 参考CameraPhotoWorkModeType_e枚举定义
     * @return 参考app_config.h错误码定义
     */
    int InterfaceCmdSendGetWorkMode(int &workMode);


    /**
     * @brief 开始相机采集回调
     * @param [in] data: 协议数据
     */
    static void InterfaceStartPhoto(UpperDataProtocolType_t &data, void *userData);

    /**
     * @brief 相机模式选择回调
     * @param [in] data: 协议数据
     */
    static void InterfacePhotoModeSelect(UpperDataProtocolType_t &data, void *userData);

    /**
     * @brief KB矫正使能回调
     * @param [in] data: 协议数据
     */
    static void InterfaceCalibEnable(UpperDataProtocolType_t &data, void *userData);

    /**
     * @brief TDI推扫方向回调
     * @param [in] data: 协议数据
     */
    static void InterfaceTdiDirection(UpperDataProtocolType_t &data, void *userData);


    /**
     * @brief 通过抽帧比获取抽帧比相关参数
     * @param [in] ratio: 抽帧比
     * @param [out] param: 相关参数
     * @return 参考app_config.h错误码定义
     */
    int GetFrameExtParamWithRatio(InterfaceFrameExtType_e ratio, InterfaceFrameExtType_t &param);

    /**
     * @brief 图传下传通道图像抽帧比回调
     * @param [in] data: 协议数据
     */
    static void InterfacePhotoFrameExt(UpperDataProtocolType_t &data, void *userData);

    /**
     * @brief 接口板遥测获取回调
     * @param [in] data: 协议数据
     */
    static void InterfaceGetTelemetry(UpperDataProtocolType_t &data, void *userData);

    /**
     * @brief 设置相机曝光回调
     * @param [in] data: 协议数据
     */
    static void InterfaceSetCameraExp(UpperDataProtocolType_t &data, void *userData);


    /**
     * @brief 设置相机测试模式
     * @param [in] data: 协议数据
     */
    static void InterfaceSetCameraDebugMode(UpperDataProtocolType_t &data, void *userData);

    /**
     * @brief 设置相机触发模式
     * @param [in] data: 协议数据
     */
    static void InterfaceSetCameraSemMode(UpperDataProtocolType_t &data, void *userData);


    static void InterfaceMesWsRawSend(UpperDataProtocolType_t &data, void *userData);

    static void InterfaceMesGnssFormatSend(UpperDataProtocolType_t &data, void *userData);

    static void InterfaceMesPosResSend(UpperDataProtocolType_t &data, void *userData);

    /**
     * @brief 电源上电回调
     * @param [in] data: 协议数据
     */
    static void InterfacePowerUp(UpperDataProtocolType_t &data, void *userData);

    /**
     * @brief 电源下电回调
     * @param [in] data: 协议数据
     */
    static void InterfacePowerDown(UpperDataProtocolType_t &data, void *userData);



    /**
     * @brief 发送KB参数文件到指定地址
     * @param [in] kbFile: KB文件路径
     * @param [in] dst: 目标地址
     * @return true:成功 false:失败
     */
    static bool SendKBcalib(const std::string &kbFile, uint64_t dstPhyAddr);

    /**
     * @brief 设置接口板FPGA初始化寄存器
     */
    void SetInterfaceFpgaInitReg(void);

    /**
     * @brief 设置接口板FPGA 启动传输寄存器
     */
    void SetInterfaceFpgaStartReg(void);

    /**
     * @brief 设置接口板FPGA 停止传输寄存器
     */
    void SetInterfaceFpgaStopReg(void);


    int GetRegistersInPath(const std::string xmlPath, const std::string& base_path);

    /**
     * @brief 尝试从相机内获取更新配置信息，在相机上电时尝试更新配置信息
     */
    void TryToUpdateCameraConfig(void);

    /**
     * @brief 设置接口板FPGA 图像宽度寄存器
     * @param [in] mode: 图像模式
     */
    void SetInterfaceFpgaImageWHReg(InterfaceImageModeType_t mode);

    /**
     * @brief 获取命令回复相机错误码
     * @param [in] boardCamId: 接口板板对应相机ID(1 2 3)
     * @return CMDResponseErrCodeType_e 命令返回错误码枚举
     */
    CMDResponseErrCodeType_e GetCameraResponseErrorCode(int boardCamId);

private:
    
    int index;
    bool isvirtual;

    std::thread *InterfaceThread_;        /**< 焦面板线程句柄 */
    std::atomic<bool> InterfaceThreadQuite_; /**< 焦面板线程退出标志 */

    std::thread *InterfacePosThread_;     /**< 焦面板POS线程句柄 */
    std::atomic<bool> InterfacePosThreadQuite_; /**< 焦面板POS线程退出标志 */

    int interfaceId_;                     /**< 焦面板ID */

    int *system_ctrl_virtual_addr = NULL;   /**< 系统控制虚拟地址,用于配置PL端寄存器 */
    int *pos_data_virtual_addr = NULL;      /**< POS辅助数据虚拟地址,用于转发辅助数据 */

    uint64_t curInterfaceBaseAddr_ = 0;     /**< 当前接口板基地址 */
    

    std::unique_ptr<hardware::Duart> duartUnique_;   /**< Duart句柄 */


    std::unique_ptr<BlockQueue<UpperDataProtocolType_t>>    dataQueue_;   /**< 协议数据投递队列 */
    std::unique_ptr<BlockQueue<UpperDataProtocolType_t>>    posQueue_;    /**< 协议POS数据投递队列 */

    std::map<InterfaceCtrlCMDIdType_e, InterfaceCallback> interfaceMap_; /**< 接口板回调函数表 */
    std::map<InterfaceCtrlPosDataIdType_e, InterfaceCallback> interfacePosMap_; /**< 接口板POS数据回调函数表 */

    /**
     * @brief 抽帧参数表
     * @note 具体值参考FPGA给出的寄存器地址说明
     */
    InterfaceFrameExtType_t framExtList_[6] = {
        { INTERFACE_FRAME_EXT_0,    0,  0 },
        { INTERFACE_FRAME_EXT_2,    1,  1 },
        { INTERFACE_FRAME_EXT_4,    3,  1 },
        { INTERFACE_FRAME_EXT_8,    7,  1 },
        { INTERFACE_FRAME_EXT_16,   15, 1 },
        { INTERFACE_FRAME_EXT_32,   31, 1 },
    };

    bool posAssistDataTranEn;   /**< POS辅助数据传输使能 */
    bool kbParamFileTranEn;     /**< KB参数文件传输使能 */

    std::atomic<bool> powerUpOrDown;  /**< 电源上下电状态 true:上电, false:下电 */
};


#endif
