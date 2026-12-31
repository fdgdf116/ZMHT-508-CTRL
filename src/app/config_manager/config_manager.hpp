/**
 * @file    config_manager.hpp
 * @brief   配置管理模块
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#ifndef CONFIG_MANAGER_HPP_
#define CONFIG_MANAGER_HPP_

#include <functional>
#include "json.hpp"
#include "app_config.h"
#include "misc_tools.hpp"

using json = nlohmann::json;

#define CONFIG_MANAGER_DEBUG_EN     (0)     /**< 配置管理模块打印 */


/**
 * @brief 相机触发模式枚举
 */
typedef enum CameraTriggerModeType_e {
    CAMERA_TRIGGER_EXTERNAL = 0,     /**< 外触发 */
    CAMERA_TRIGGER_INTERNAL = 1,     /**< 内触发 */
} CameraTriggerModeType_e;

/**
 * @brief 相机外触发周期选择
 */
typedef enum CameraExtTriggerSelectType_e {
    CAMERA_EXT_TRIGGER_FIXED_PARAM = 0,      /**< 固定参数上传 */
    CAMERA_EXT_TRIGGER_AUTO_CALCULATE = 1,   /**< 自行解算 */
} CameraExtTriggerSelectType_e;

/**
 * @brief 相机图像工作模式
 */
typedef enum CameraPhotoWorkModeType_e {
    CAMERA_PHOTO_WORK_NORMAL  = 0,          /**< 正常模式 */
    CAMERA_PHOTO_WORK_DEBUG_1 = 1,          /**< 测试模式1 */
    CAMERA_PHOTO_WORK_DEBUG_2 = 2,          /**< 测试模式2 */
    CAMERA_PHOTO_WORK_DEBUG_3 = 3           /**< 测试模式3 */
} CameraPhotoWorkModeType_e;




/**
 * @brief 上位机网络配置
 */
typedef struct NetConfigUpperType_t {
    std::string NIC;                        /**< 使用网卡名称 */
    std::string ListenCmdPort;              /**< 命令端口 */
    std::string ListenAiDataPort;           /**< Ai切片数据端口 */
    std::string ListenInterfaceDataPort;    /**< 接口板原始数据端口 */
}NetConfigUpperType_t;

/**
 * @brief AI板网络配置
 */
typedef struct NetConfigAiBoardType_t {
    std::string PeerAddr;     /**< 对端地址 */
    std::string PeerCmdPort;  /**< 命令端口 */
}NetConfigAiBoardType_t;

/**
 * @brief 存储板网络配置
 */
typedef struct NetConfigSaveBoardType_t {
    std::string PeerAddr;     /**< 对端地址 */
    std::string PeerCmdPort;  /**< 命令端口 */
}NetConfigSaveBoardType_t;

/**
 * @brief 际上惯导网络配置
 */
typedef struct NetConfigGeosunPosType_t {
    std::string NIC;                    /**< 使用网卡名称 */
    std::string ListenPosDataPort;      /**< POS辅助数据端口 */
}NetConfigGeosunPosType_t;

/**
 * @brief 网络配置
 */
typedef struct NetConfigType_t {
    NetConfigUpperType_t        upper;          /**< 上位机 */
    NetConfigAiBoardType_t      ai_board;       /**< ai板 */
    NetConfigSaveBoardType_t    save_board;     /**< 存储板 */
    NetConfigGeosunPosType_t    geosun_pos;     /**< 际上惯导 */
}NetConfigType_t;

/**
 * @brief 接口板KB参数路径
 */
typedef struct KbFileInterfaceType_t {
    std::string Camera1KbFilePath;              /**< 相机1 Kb文件路径 */
    std::string Camera2KbFilePath;              /**< 相机2 Kb文件路径 */
    std::string Camera3KbFilePath;              /**< 相机3 Kb文件路径 */
}KbFileInterfaceType_t;

/**
 * @brief KB参数配置信息
 */
typedef struct KbFileConfigType_t {
    KbFileInterfaceType_t interface1;           /**< 接口板1 */
    KbFileInterfaceType_t interface2;           /**< 接口板2 */
    KbFileInterfaceType_t interface3;           /**< 接口板3 */
}KbFileConfigType_t;


/**
 * @brief 相机组配置结构体
 */
typedef struct CameraConfigCamGropType_t {
    std::string cameraVersion;                          /**< 相机固件版本 */
    std::string cameraSerial;                           /**< 相机序列号 */
    CameraTriggerModeType_e triggerMode;                /**< 相机触发模式 */
    uint32_t expTime;                                   /**< 曝光时间 */
    CameraPhotoWorkModeType_e workMode;                 /**< 图像工作模式 */
} CameraConfigCamGropType_t;

/**
 * @brief 相机参数配置结构体
 */
typedef struct CameraConfigType_t {
    CameraConfigCamGropType_t camera[8];                /**< 相机 */
    CameraExtTriggerSelectType_e extTriggerSelect;      /**< 外触发周期选择 */
} CameraConfigType_t;


class ConfigManager
{
public:
    /**
     * @brief 构造函数
     */
    ConfigManager();


    /**
     * @brief 析构函数
     */
    ~ConfigManager();

    /**
     * @brief 读取网络配置信息
     * @param [out] config: 读取到的配置信息
     * @return 参考app_config.h错误码定义
     */
    static int ReadNetConfig(NetConfigType_t &config);

    /**
     * @brief 写入网络配置信息
     * @param [in] config: 待写入的配置信息
     * @return 参考app_config.h错误码定义
     */
    static int WriteNetConfig(const NetConfigType_t &config);

    /**
     * @brief 读取KB文件配置信息
     * @param [out] config: 读取到的配置信息
     * @return 参考app_config.h错误码定义
     */
    static int ReadKbCalibFileConfig(KbFileConfigType_t &config);

    /**
     * @brief 写入KB文件配置信息
     * @param [in] config: 待写入的配置信息
     * @return 参考app_config.h错误码定义
     */
    static int WriteKbCalibFileConfig(const KbFileConfigType_t &config);


    /**
     * @brief 读取相机配置信息
     * @param [out] config: 读取到的配置信息
     * @return 参考app_config.h错误码定义
     */
    static int ReadCameraConfig(CameraConfigType_t &config);

    // 锁内读取最新配置并提交修改，回调只修改数据，不执行串口操作。
    static int UpdateCameraConfig(const std::function<void(CameraConfigType_t &)> &update);

private:
    static int ReadCameraConfigUnlocked(CameraConfigType_t &config);
    static int WriteCameraConfigUnlocked(const CameraConfigType_t &config);
};

#endif
