/**
 * @file    app_config.hpp
 * @brief   app config
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */
#ifndef APP_CONFIG_H_
#define APP_CONFIG_H_

#include "fw_log.hpp"
#include <vector>

// TODO: 设备名称暂时放在这里，后续在规划
#define AI_BOARD_TYPE_NAME                      "AI_Board"              /**< AI板类型名称 */
#define SAVE_BOARD_TYPE_NAME                    "Save_Board"            /**< 存储板类型名称 */
#define INTERFACE_BOARD_TYPE_NAME_ONE           "Interface_Board_One"   /**< 接口板1类型名称 */  
#define INTERFACE_BOARD_TYPE_NAME_TWO           "Interface_Board_Two"   /**< 接口板2类型名称 */ 
#define INTERFACE_BOARD_TYPE_NAME_THREE         "Interface_Board_Three" /**< 接口板3类型名称 */ 
#define MASTER_CTL_BOARD_TYPE_NAME              "Master_Ctrl_board"     /**< 主控板类型名称 */
#define UPPER_COMM_TYPE_NAME                    "Upper_Comm"            /**< 上位机通信类型名称 */
#define GEOSUN_POS_TYPE_NAME                    "Geosun_Pos"            /**< 际上惯导类型名称 */


#define FIRMEWARE_APP_HOME_PATH                 "/mnt/appfs/part/part_00000/bin/master_ctrl/app"       /**< 固件包根路径 */

#define SAVE_BOARD_XML_PATH                     "config/OtherConfig/SaveRegBoard.xml"        /**< 存储板XML文件路径 */
#define MASTER_CTRL_BOARD_XML_PTAH              "config/OtherConfig/MasterCtrlRegBoard.xml"  /**< 主控板XML文件路径 */
#define INTERFACE_BOARD_1_XML_PATH              "config/OtherConfig/interfaceRegBoard1.xml"  /**< 接口板1 XML文件路径 */
#define INTERFACE_BOARD_2_XML_PATH              "config/OtherConfig/interfaceRegBoard2.xml"  /**< 接口板2 XML文件路径 */
#define INTERFACE_BOARD_3_XML_PATH              "config/OtherConfig/interfaceRegBoard3.xml"  /**< 接口板3 XML文件路径 */


#define NET_CONFIG_FILE_PATH                    "config/NetConfig/NetConfig.json"           /**< 网络配置文件路径 */
#define KB_FILE_CONFIG_PATH                     "config/CalibConfig/KbCalibFile.json"       /**< KB参数配置文件路径 */
#define CAMERA_CONFIG_PATH                      "config/SensorConfig/CameraConfig.json"     /**< 相机配置文件路径 */


#define FWLOG_ZLOG_CONF_FILE                    "config/OtherConfig/zlog.conf"              /**< zlog配置文件路径 */
#define FWLOG_FILE_SAVE_NAME                    "fwlog"                                     /**< zlog日志文件名称 */
#define FWLOG_FILE_SAVE_PATH                    "/run/media/mmcblk0p2/fw_log"               /**< zlog日志文件路径 */



#define HOST_NET_INTERFACE_NAME                 "eth0"                  /**< 主机网卡名称 */

#define FW_SUCCESS      (0)         /**< 操作成功 */
#define FW_ERROR        (-1)        /**< 通用错误码 */


#define UPPER_NET_CMD_HEAD_CTL      (0xEB90)                            /**< 上位机网络协议遥控帧头 */
#define UPPER_NET_CMD_HEAD_TEL      (0xEBA0)                            /**< 上位机网络协议遥测帧头 */
#define UPPER_NET_CMD_HEAD_RES      (0xEBB0)                            /**< 上位机网络协议返回结果帧头 */
#define UPPER_NET_CMD_HEAD_IMAGE    (0x03CCF0FF)                        

/**
 * @brief 设备ID枚举
 */
typedef enum DeviceIdType_e {
    DEVICE_ID_MASTER_CTRL = 0x00,       /**< 主控板 */
    DEVICE_ID_MASTER_CTRL_CAMERA = 0x01, /**< 主控板相机，用于独立出来相机遥测 */
    
    DEVICE_ID_SAVE_BOARD  = 0x10,       /**< 存储板 */
    DEVICE_ID_IF1_BOARD  = 0x20,        /**< 焦面板1 */
    DEVICE_ID_IF2_BOARD  = 0x21,        /**< 焦面板2 */
    DEVICE_ID_IF3_BOARD  = 0x22,        /**< 焦面板3 */
    DEVICE_ID_AI_BOARD   = 0x30,        /**< AI板 */

    /* 内部ID，用于转发标识 */
    DEVICE_ID_UPPER      = 0x40,        /**< 上位机, 实际协议好像没有上位机设备ID，这里只是主控板用于转发标识，不用与实际组包 */
    DEVICE_ID_UPPER_DMA_DATA = 0x41,    /**< 上位机DMA数据端口，同样不参与组包，只是主控板用于转发标识 */
    DEVICE_ID_UPPER_AI_DATA  = 0x42,    /**< 上位机AI数据端口，同上*/
    DEVICE_ID_UPPER_CTRL_DMA_CLEAR = 0x43,  /**< 上位机控制，清空DMA缓冲数据 */
}DeviceIdType_e;

/**
 * @brief AI板指令ID枚举
 */
typedef enum AiDeviceCMDIdType_e {
    AI_CMD_FPGA             = 0x0000,   /**< FPGA相关 */
    AI_CMD_AI               = 0x0100,   /**< AI相关 */
    AI_CMD_START_DETECT     = 0x0200,   /**< 开始检测 */
    AI_CMD_IMAGE_TRANS      = 0x0300,   /**< 图像传输 */
    AI_CMD_STATUS_GET       = 0x0400,   /**< 状态获取 */

    AI_CMD_END              = 0xFFFF

}AiDeviceCMDIdType_e;
    
/**
 * @brief 主控板指令ID枚举
 */
typedef enum MasterCtrlCMDIdType_e {
    CTRL_CMD_POWER_CAMERA       = 0x0000,       /**< 相机电源控制 */
    CTRL_CMD_POWER_INTERFACE_1  = 0x0001,       /**< 接口板1电源控制 */
    CTRL_CMD_POWER_INTERFACE_2  = 0x0002,       /**< 接口板2电源控制 */
    CTRL_CMD_POWER_INTERFACE_3  = 0x0003,       /**< 接口板3电源控制 */
    CTRL_CMD_POWER_SAVE         = 0x0004,       /**< 存储板电源控制 */
    CTRL_CMD_POWER_AI           = 0x0005,       /**< AI板电源控制 */
    CTRL_CMD_FAN_SPEED          = 0x0006,       /**< 风扇转速控制 */

    CTRL_CMD_COMPRESS_DOWN      = 0x0100,       /**< 压缩下传控制 */

    CTRL_CMD_SET_CAMERA_EXP           = 0x0200, /**< 设置相机曝光 */
    CTRL_CMD_SET_CAMERA_DEBUG_MODE    = 0x0201, /**< 设置相机测试模式 */
    CTRL_CMD_SET_CAMERA_SEM_MODE      = 0x0202, /**< 设置相机外触发模式 */  

    CTRL_CMD_SAVE_TEMPERATURE_REPORT = 0x0300,  /**< 存储板温度异常上报 */

    CTRL_CMD_EXT_TRIGGER_CYCLE_SELECT = 0x0400, /**< 外触发周期选择 */
    CTRL_CMD_EXT_TRIGGER_SET_PARAM    = 0x0401, /**< 外触发周期参数设置 */
    CTRL_CMD_EXT_TRIGGER_START        = 0x0402, /**< 外触发启动 */

    CTRL_CMD_TELEMETRY          = 0x1111,       /**< 获取遥测 */
    CTRL_CMD_TELEMETRY_CAMERA   = 0x1112,       /**< 获取相机遥测 */

    /* 内部命令，用于主控板workmanager内部转发 */
    CTRL_CMD_INTERNAL_SAVE_TEMPERATURE_ABNORMAL = 0xF100,       /**< 存储板温度异常 */

}MasterCtrlCMDIdType_e; 


/**
 * @brief 主控板POS数据ID枚举
 */
typedef enum MasterCtrlPosDataIdType_e {

    /* 内部命令，用于主控板workmanager内部转发 */
    CTRL_CMD_INTERNAL_MES_GNSS_FORMAT_SEND          = 0x006A,       /**< POS gnss格式数据发送 */
}MasterCtrlPosDataIdType_e;


/**
 * @brief 接口板指令ID枚举
 */
typedef enum InterfaceCtrlCMDIdType_e {
    /* 外部命令，由上位机下发 */
    INTERFACE_CMD_START_PHOTO                   = 0x0000,       /**< 开始相机采集 */
    INTERFACE_CMD_PHOTO_MODE_SELECT             = 0x0001,       /**< 相机模式选择 */
    INTERFACE_CMD_PHOTO_CALIBE_ENABLE           = 0x0002,       /**< 矫正开关 */
    INTERFACE_CMD_PHOTO_TDI_DIRECTION           = 0x0003,       /**< TDI图像推扫方向 */
    INTERFACE_CMD_PHOTO_FRAME_EXT_CTRL          = 0x0300,       /**< 主控板图传下传通道图像抽帧比 */
    INTERFACE_CMD_PHOTO_FRAME_EXT_AI            = 0x0301,       /**< AI板图传下传通道图像抽帧比 */

    INTERFACE_CMD_TELEMETRY                     = 0x0400,       /**< 状态获取 */


    /* 内部命令，用于主控板workmanager内部转发 */
    INTERFACE_CMD_INTERNAL_POWER_UP             = 0xF100,       /**< 接口板电源上电 */
    INTERFACE_CMD_INTERNAL_POWER_DOWN           = 0xF101,       /**< 接口板电源下电 */

    INTERFACE_CMD_INTERNAL_SET_CAMERA_EXP       = 0xF200,       /**< 接口板设置相机曝光 */
    INTERFACE_CMD_INTERNAL_CAMERA_DEBUG_MODE    = 0xF210,       /**< 接口板设置相机测试模式 */
    INTERFACE_CMD_INTERNAL_CAMERA_SEM_MODE      = 0xF220,       /**< 接口板设置相机触发模式 */
}InterfaceCtrlCMDIdType_e;

/**
 * @brief 接口板POS数据ID枚举
 */
typedef enum InterfaceCtrlPosDataIdType_e {

    /* 内部命令，用于主控板workmanager内部转发 */
    INTERFACE_CMD_MES_WS_RAW_SEND               = 0x0005,       /**< POS ws原始数据发送 */
    INTERFACE_CMD_MES_GNSS_FORMAT_SEND          = 0x006A,       /**< POS gnss格式数据发送 */
    INTERFACE_CMD_MES_POS_RES_SEND              = 0x00D0,       /**< POS 结果数据发送 */

}InterfaceCtrlPosDataIdType_e;


/**
 * @brief 存储板指令ID枚举
 */
typedef enum SaveCtrlCMDIdType_e {
    SAVE_CMD_RECORD_START   = 0x0000,       /**< 开始记录 */
    SAVE_CMD_RECORD_STOP    = 0x0100,       /**< 停止记录 */
    SAVE_CMD_DELETE_FILE    = 0x0200,       /**< 删除文件 */
    SAVE_CMD_GET_FILE_LIST  = 0x0300,       /**< 获取文件列表 */

    SAVE_CMD_UNKNOW_CMD     = 0x0400,       /**< 未知命令，暂时保留此ID */

    SAVE_CMD_AI_RECORD_CTRL = 0x0600,       /**< AI板记录控制 */

    SAVE_CMD_STATUS_GET     = 0x0700,       /**< 状态获取 */
}SaveCtrlCMDIdType_e;




/**
 * @brief 命令回复错误码
 */
typedef enum CMDResponseErrCodeType_e {
    CMD_RESPONSE_SUCCESS = 0,                       /**< 成功 */
    CMD_RESPONSE_UNKNOW_ERROR,                      /**< 未知错误 */
    CMD_RESPONSE_INVALID_CMD,                       /**< 无效命令 */
    CMD_RESPONSE_AI_BOARD_NOT_CONNECTED,            /**< AI板未连接 */
    CMD_RESPONSE_SAVE_BOARD_NOT_CONNECTED,          /**< 存储板未连接 */
    CMD_RESPONSE_INTERFACE_BOARD_NOT_CONNECTED,     /**< 接口板未连接 */
    CMD_RESPONSE_CAMERA_COMM_ERROR,                 /**< 相机通信异常 */
    CMD_RESPONSE_INTERFACE_BOARD_REPEAT_UP,         /**< 接口板重复上电 */
    CMD_RESPONSE_INTERFACE_BOARD_RESET_ERROR,       /**< 接口板复位失败 */
    CMD_RESPONSE_INTERFACE_BOARD_KB_TRAN_ERROR,     /**< 接口板KB文件传输失败 */
    CMD_RESPONSE_MASTER_COMPRESS_DOWN_REPEAT_START, /**< 主控板压缩下传重复启动 */
    CMD_RESPONSE_CAMERA_CONFIG_VISIT_FAILED,        /**< 相机配置文件访问失败 */
    CMD_RESPONSE_CAMERA_TRIGGER_DIFFERENT,          /**< 相机触发模式不一致 */
    CMD_RESPONSE_EXT_TRIGGER_HAS_INTERNAL,          /**< 相机外触发启动失败,相机存在内触发模式 */
    CMD_RESPONSE_CAMERA_1_COMM_ERROR,               /**< 相机1通信异常 */
    CMD_RESPONSE_CAMERA_2_COMM_ERROR,               /**< 相机2通信异常 */
    CMD_RESPONSE_CAMERA_3_COMM_ERROR,               /**< 相机3通信异常 */
    CMD_RESPONSE_CAMERA_4_COMM_ERROR,               /**< 相机4通信异常 */
    CMD_RESPONSE_CAMERA_5_COMM_ERROR,               /**< 相机5通信异常 */
    CMD_RESPONSE_CAMERA_6_COMM_ERROR,               /**< 相机6通信异常 */
    CMD_RESPONSE_CAMERA_7_COMM_ERROR,               /**< 相机7通信异常 */
    CMD_RESPONSE_CAMERA_8_COMM_ERROR,               /**< 相机8通信异常 */


    /* Max Value 255 */
} CMDResponseErrCodeType_e;


/**
 * @brief DMA数据结构体
 */
typedef struct DmaDataType_t {
    const char *dmaDataAddr;        /**< dma数据地址 */
    uint32_t    dmaDataLen;         /**< dma数据长度 */
}DmaDataType_t;

/**
 * @brief 上位机数据协议结构体
 * @note EB90帧头格式
 */
typedef struct UpperDataProtocolType_t {
    /**
     * @todo 4字节帧头，用于AI切片数据帧头判断，这里和该结构体定义冲突，后续拆分优化
     */
    uint32_t    head_;

    /**
     * @todo dma数据，用于回传给上位机数据端口，这里和改结构体定义冲突，后续拆分优化
     */
    DmaDataType_t dmaData;


    uint16_t    head;               /**< 协议头 */
    uint16_t    count;              /**< 帧计数 */
    uint8_t     len;                /**< 数据长度 */
    uint8_t     devId;              /**< 设备ID */
    uint16_t    cmdId;              /**< 指令ID */     
    uint8_t     checkSum;           /**< 校验 */

    std::vector<uint8_t> frame;     /**< 完整原始数据 */
}UpperDataProtocolType_t;

typedef struct PosDataProtocolType_t_ {
    uint16_t head;
    uint16_t message_id;
    uint16_t len;
    std::vector<uint8_t> frame;
}PosDataProtocolType_t;


template<class T>
std::vector<uint8_t> to_bytes_vec(const T& obj)
{
    static_assert(std::is_trivially_copyable<T>::value,
                  "T must be trivially copyable.");
    std::vector<uint8_t> v(sizeof(T));
    std::memcpy(v.data(), &obj, sizeof(T));
    return v;
}
#endif