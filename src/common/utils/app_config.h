/**
 * @file    app_config.hpp
 * @brief   app config
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */
#ifndef APP_CONFIG_H_
#define APP_CONFIG_H_

#include "fw_log.hpp"

// TODO: 设备名称暂时放在这里，后续在规划
#define AI_BOARD_TYPE_NAME                      "AI_Board"              /**< AI板类型名称 */
#define SAVE_BOARD_TYPE_NAME                    "Save_Board"            /**< 存储板类型名称 */
#define INTERFACE_BOARD_TYPE_NAME               "Interface_Board"       /**< 接口板类型名称 */
#define UPPER_COMM_TYPE_NAME                    "Upper_Comm"            /**< 上位机通信类型名称 */
#define GEOSUN_POS_TYPE_NAME                    "Geosun_Pos"            /**< 际上惯导类型名称 */


#define FW_SUCCESS      (0)         /**< 操作成功 */
#define FW_ERROR        (-1)        /**< 通用错误码 */



#endif