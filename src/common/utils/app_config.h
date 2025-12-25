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
#define INTERFACE_BOARD_TYPE_NAME               "Interface_Board"       /**< 接口板类型名称 */
#define MASTER_CTL_BOARD_TYPE_NAME              "Master_Ctrl_board"     /**< 主控板类型名称 */
#define UPPER_COMM_TYPE_NAME                    "Upper_Comm"            /**< 上位机通信类型名称 */
#define GEOSUN_POS_TYPE_NAME                    "Geosun_Pos"            /**< 际上惯导类型名称 */


#define FW_SUCCESS      (0)         /**< 操作成功 */
#define FW_ERROR        (-1)        /**< 通用错误码 */


#define UPPER_NET_CMD_HEAD_CTL      (0xEB90)                            /**< 上位机网络协议遥控帧头 */
#define UPPER_NET_CMD_HEAD_TEL      (0xEBA0)                            /**< 上位机网络协议遥测帧头 */

/**
 * @brief 设备ID枚举
 */
typedef enum DeviceIdType_e {
    DEVICE_ID_MASTER_CTRL = 0x00,       /**< 主控板 */
    DEVICE_ID_SAVE_BOARD  = 0x10,       /**< 存储板 */
    DEVICE_ID_IF1_BOARD  = 0x20,        /**< 焦面板1 */
    DEVICE_ID_IF2_BOARD  = 0x21,        /**< 焦面板2 */
    DEVICE_ID_IF3_BOARD  = 0x23,        /**< 焦面板3 */
    DEVICE_ID_AI_BOARD   = 0x30,        /**< AI板 */
    DEVICE_ID_UPPER      = 0x40,        /**< 上位机, 实际协议好像没有上位机设备ID，这里只是主控板用于转发标识，不用与实际组包 */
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
 * @brief 上位机数据协议结构体
 * @note EB90帧头格式
 */
typedef struct UpperDataProtocolType_t {
    uint16_t    head;               /**< 协议头 */
    uint16_t    count;              /**< 帧计数 */
    uint8_t     len;                /**< 数据长度 */
    uint8_t     devId;              /**< 设备ID */
    uint16_t    cmdId;              /**< 指令ID */     
    uint8_t     checkSum;           /**< 校验 */

    std::vector<uint8_t> frame;     /**< 完整原始数据 */
}UpperDataProtocolType_t;

#endif