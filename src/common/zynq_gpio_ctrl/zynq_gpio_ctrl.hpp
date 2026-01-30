/**
 * @file    zynq_gpio_ctrl.hpp
 * @brief   ZYNQ GPIO控制模块
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#ifndef ZYNQ_GPIO_CTRL_HPP_
#define ZYNQ_GPIO_CTRL_HPP_

#include <stdint.h>
#include <string>

#include "app_config.h"

#define ZYNQ_GPIO_DEBUG_EN               (0)                                    /**< GPIO调试打印开关 */

#define ZYNQ_GPIO_EXPORT_NODE            "/sys/class/gpio/export"               /**< GPIO 导出节点 */
#define ZYNQ_GPIO_DIRECTION_NODE         "/sys/class/gpio/gpio%d/direction"     /**< GPIO 方向节点 */
#define ZYNQ_GPIO_VALUE_NODE             "/sys/class/gpio/gpio%d/value"         /**< GPIO 数值节点 */


/**
 * @brief ZYNQ GPIO方向枚举
 */
typedef enum ZynqGpioDirectionType_e {
    ZYNQ_GPIO_DIRECTION_OUT = 0,        /**< 输出模式 */
    ZYNQ_GPIO_DIRECTION_IN  = 1,        /**< 输入模式 */
}ZynqGpioDirectionType_e;


/**
 * @brief ZYNQ GPIO信息结构体
 */
typedef struct ZynqGpioCtrlInfoType_t {
    uint32_t gpio_base_id;                      /**< GPIO PS端ID */
    uint32_t gpio_offset_id;                    /**< GPIO ID偏移 */
    ZynqGpioDirectionType_e gpio_direction;     /**< GPIO 方向 */
    uint8_t  gpio_out_def_value;                /**< GPIO 输出模式默认电平 */
    
    std::string gpio_fun_name;                  /**< GPIO 引脚功能名称 */
} ZynqGpioCtrlInfoType_t;



class ZynqGpioCtrl
{
public:
    /**
     * @brief 构造函数
     * @param [in] info: GPIO信息结构体
     */
    ZynqGpioCtrl(ZynqGpioCtrlInfoType_t &info);


    /**
     * @brief 析构函数
     */
    ~ZynqGpioCtrl();


    /**
     * @brief ZYNQ GPIO初始化
     * @return int
     * @retval 参考app_config.h中错误码定义
     */
    int ZynqGpioInit(void);

    /**
     * @brief 设置GPIO值
     * @param [in] value: 设置的值， 0 || 1
     * @retval 参考app_config.h中错误码定义
     */
    int ZynqGpioSetValue(uint32_t value);

    /**
     * @brief 获取GPIO值
     * @param [out] value: 获取的值， 0 || 1
     * @retval 参考app_config.h中错误码定义
     */
    int ZynqGpioGetValue(uint32_t &value);

private:
    /**
     * @brief 检查GPIO节点是否已存在
     * @param [in] gpioID: GPIO ID
     * @return bool true: 已存在, false: 不存在
     */
    bool checkGpioExists(int gpioID);


private:
    ZynqGpioCtrlInfoType_t info_;       /**< GPIO信息 */
    int value_fd_;                      /**< 数值节点描述符 */

};


#endif

