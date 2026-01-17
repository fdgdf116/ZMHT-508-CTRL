/**
 * @file    config_manager.hpp
 * @brief   配置管理模块
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#ifndef CONFIG_MANAGER_HPP_
#define CONFIG_MANAGER_HPP_

#include "json.hpp"
#include "app_config.h"

using json = nlohmann::json;

#define CONFIG_MANAGER_DEBUG_EN     (0)     /**< 配置管理模块打印 */

#define NET_CONFIG_FILE_PATH        "../config/NetConfig/NetConfig.json"    /**< 网络配置文件路径 */
#define KB_FILE_CONFIG_PATH         "../config/CalibConfig/KbCalibFile.json"    /**< KB参数配置文件路径 */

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

};



#endif