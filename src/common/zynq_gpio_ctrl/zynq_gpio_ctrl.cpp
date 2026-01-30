/**
 * @file    zynq_gpio_ctrl.cpp
 * @brief   ZYNQ GPIO控制模块
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>

#include "zynq_gpio_ctrl.hpp"
#include "fw_log.hpp"


/**
 * @brief 构造函数
 * @param [in] info: GPIO信息结构体
 */
ZynqGpioCtrl::ZynqGpioCtrl(ZynqGpioCtrlInfoType_t &info)
{
    info_ = info;
    value_fd_ = -1;
}


/**
 * @brief 析构函数
 */
ZynqGpioCtrl::~ZynqGpioCtrl()
{
    if (value_fd_ > 0) {
        close(value_fd_);
        value_fd_ = -1;
    }
}

/**
 * @brief 检查GPIO节点是否已存在
 * @param [in] gpioID: GPIO ID
 * @return bool true: 已存在, false: 不存在
 */
bool ZynqGpioCtrl::checkGpioExists(int gpioID)
{
    char path[128] = {0};
    struct stat st;
    
    // 检查GPIO目录是否存在
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%d", gpioID);
    
    if (stat(path, &st) == 0 && S_ISDIR(st.st_mode)) {
        FWLOG_INFO("GPIO%d already exists", gpioID);
        return true;
    }
    
    return false;
}


/**
 * @brief ZYNQ GPIO初始化
 * @return int
 * @retval 参考app_config.h中错误码定义
 */
int ZynqGpioCtrl::ZynqGpioInit(void)
{
    int ret = FW_SUCCESS;
    char buf[128] = {0};
    int gpioID = info_.gpio_base_id + info_.gpio_offset_id;
    int temp_fd = -1;
    ssize_t write_len = 0;
    bool gpioAlreadyExported = false;

    do {
        // 如果节点已经被导出了，跳过导出步骤
        gpioAlreadyExported = checkGpioExists(gpioID);
        if (!gpioAlreadyExported) {

            temp_fd = open(ZYNQ_GPIO_EXPORT_NODE, O_WRONLY);
            if (temp_fd < 0) {
                FWLOG_ERROR("Can't open export node %s! Error: %s", 
                        ZYNQ_GPIO_EXPORT_NODE, strerror(errno));
                ret = FW_ERROR;
                break;
            }

            snprintf(buf, sizeof(buf), "%d", gpioID);
            FWLOG_INFO("Export %s func gpio, id: %d + %d = %d", 
                    info_.gpio_fun_name.c_str(), 
                    info_.gpio_base_id, 
                    info_.gpio_offset_id, 
                    gpioID);

            write_len = write(temp_fd, buf, strlen(buf));
            if (write_len < 0) {
                FWLOG_ERROR("Write export failed! Error: %s", strerror(errno));
                ret = FW_ERROR;
                close(temp_fd);
                break;
            }
            close(temp_fd);
            temp_fd = -1;

            usleep(100000); // 等待100ms，确保节点创建完成

        }

        snprintf(buf, sizeof(buf), ZYNQ_GPIO_DIRECTION_NODE, gpioID);
        temp_fd = open(buf, O_RDWR);
        if (temp_fd < 0) {
            FWLOG_ERROR("Can't open direction %s node! Error: %s", 
                       buf, strerror(errno));
            ret = FW_ERROR;
            break;
        }

        const char *direction_str = (info_.gpio_direction == ZYNQ_GPIO_DIRECTION_OUT) ? "out" : "in";
        write_len = write(temp_fd, direction_str, strlen(direction_str));
        if (write_len < 0) {
            FWLOG_ERROR("Write direction failed! Error: %s", strerror(errno));
            ret = FW_ERROR;
            close(temp_fd);
            break;
        }
        close(temp_fd);
        temp_fd = -1;

        snprintf(buf, sizeof(buf), ZYNQ_GPIO_VALUE_NODE, gpioID);
        value_fd_ = open(buf, O_RDWR);
        if (value_fd_ < 0) {
            FWLOG_ERROR("Can't open value %s node! Error: %s", 
                       buf, strerror(errno));
            ret = FW_ERROR;
            break;
        }

        if (info_.gpio_direction == ZYNQ_GPIO_DIRECTION_OUT) {
            const char *def_value = info_.gpio_out_def_value ? "1" : "0";
            if (write(value_fd_, def_value, 1) < 0) {
                FWLOG_WARN("Set initial value failed for gpio %d", gpioID);
            }
        }

#if ZYNQ_GPIO_DEBUG_EN
        FWLOG_INFO("Gpio %d init success!", gpioID);
#endif
        
    } while (0);

    if (temp_fd >= 0) {
        close(temp_fd);
    }

    if (ret != FW_SUCCESS && value_fd_ < 0) {
        int unexport_fd = open("/sys/class/gpio/unexport", O_WRONLY);
        if (unexport_fd >= 0) {
            char unexport_buf[16];
            snprintf(unexport_buf, sizeof(unexport_buf), "%d", gpioID);
            write(unexport_fd, unexport_buf, strlen(unexport_buf));
            close(unexport_fd);
        }
    }

    return ret;
}

/**
 * @brief 设置GPIO值
 * @param [in] value: 设置的值， 0 || 1
 * @retval 参考app_config.h中错误码定义
 */
int ZynqGpioCtrl::ZynqGpioSetValue(uint32_t value)
{
    int ret = FW_SUCCESS;
    char buf[2] = {0}; // 只需要存储"0"或"1" + '\0'
    ssize_t write_len = 0;

    do {
        if (value_fd_ <= 0) {
            FWLOG_ERROR("This gpio not init!");
            ret = FW_ERROR;
            break;
        }

        if (info_.gpio_direction == ZYNQ_GPIO_DIRECTION_IN) {
            FWLOG_ERROR("This gpio is input, don't set value!");
            ret = FW_ERROR;
            break;
        }

        if (value != 0 && value != 1) {
            FWLOG_ERROR("Invalid gpio value: %d, only 0 or 1 allowed", value);
            ret = FW_ERROR;
            break;
        }

        snprintf(buf, sizeof(buf), "%d", value);
        write_len = write(value_fd_, buf, strlen(buf));
        
        if (write_len < 0) {
            FWLOG_ERROR("Write gpio value failed! Error: %s", strerror(errno));
            ret = FW_ERROR;
            break;
        }

        lseek(value_fd_, 0, SEEK_SET);

    } while (0);

    return ret;
}


/**
 * @brief 获取GPIO值
 * @param [out] value: 获取的值， 0 || 1
 * @retval 参考app_config.h中错误码定义
 */
int ZynqGpioCtrl::ZynqGpioGetValue(uint32_t &value)
{
    int ret = FW_SUCCESS;
    char buf[2] = {0}; // 只需要存储"0"或"1" + '\0'
    ssize_t read_len = 0;

    do {
        if (value_fd_ <= 0) {
            FWLOG_ERROR("This gpio not init!");
            ret = FW_ERROR;
            break;
        }

        lseek(value_fd_, 0, SEEK_SET);
        
        read_len = read(value_fd_, buf, sizeof(buf) - 1);
        
        if (read_len < 0) {
            FWLOG_ERROR("Read gpio value failed! Error: %s", strerror(errno));
            ret = FW_ERROR;
            break;
        }

        buf[read_len] = '\0';
        
        if (buf[0] == '0') {
            value = 0;
        } else if (buf[0] == '1') {
            value = 1;
        } else {
            FWLOG_ERROR("Invalid gpio value read: %s", buf);
            ret = FW_ERROR;
            break;
        }

#if ZYNQ_GPIO_DEBUG_EN
        FWLOG_INFO("Read gpio value: %d", value);
#endif

    } while (0);

    return ret;
}