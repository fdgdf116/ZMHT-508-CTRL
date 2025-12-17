/**
 * @file    comm_device_upper.cpp
 * @brief   上位机设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#include "comm_device_upper.hpp"

#include <thread>
#include <chrono>

/**
 * @brief 构造函数
 */
CommDeviceUpper::CommDeviceUpper()
{
    manufacturer = "ZMVision Technology";
    model = "TeleCtrlWgt";
    version = "";
    sn = "";
    status = DEVICE_STATUS_UNKNOW;
    
    netManager_ = nullptr;
}

/**
 * @brief 析构函数
 */
CommDeviceUpper::~CommDeviceUpper()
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
int CommDeviceUpper::Open()
{
    int ret = FW_SUCCESS;

    do {

        FWLOG_INFO("Start init comm device upper Resources.");
        auto network = network::NetServer_User::GetInstance();
        
        // 等待初始化完成
        std::this_thread::sleep_for(std::chrono::seconds(1));

        netManager_ = network->GetTcpManager();
        if (!netManager_) {
            FWLOG_ERROR("Upper Server get manager failed!");
            status = DEVICE_STATUS_ERROR;
            ret = FW_ERROR;
            break;
        }

        for (int i = 0; i < netManager_->config_count; i++) {
            PortConfig *c = &netManager_->configs[i];
            FWLOG_INFO("[%d]port = %d: %s mode = %s", c->port_id, c->port, c->net_port?"UDP":"TCP",c->is_server ? "server" : "client");
            
            if (!c->is_server) {
                FWLOG_INFO("Target = %s:%d", c->remote_ip, c->remote_port);
            }
            
            FWLOG_INFO("TimeOut=%d秒, Max connect=%d, map_entry_id=%d, proc_head_index=%d\n", 
                c->timeout, c->max_conn, c->map_entry_id, c->proc_head_index);
        }
        status = DEVICE_STATUS_NORMAL;

    } while (0);

    return ret;
}


/**
 * @brief Close()
 * @return 参考app_config.h错误码定义
 */
int CommDeviceUpper::Close()
{
    FWLOG_INFO("Start release compute device upper Resources.");

    netManager_->running = false;
    // 安全关闭TCP连接
    safe_tcp_close(netManager_);
    // 调用管理器关闭函数
    tcp_manager_close(netManager_);
    return 0;
}

/**
 * @brief Read()
 * @return 参考app_config.h错误码定义
 */
int CommDeviceUpper::Read(void *buf, size_t len, int timeout)
{
    FWLOG_WARN("No support Read");
    return 0;
}

/**
 * @brief Write()
 * @return 参考app_config.h错误码定义
 */
int CommDeviceUpper::Write(void *buf, size_t len, int timeout)
{
    FWLOG_WARN("No support Write");
    return 0;
}

/**
 * @brief Ctrl()
 * @return 参考app_config.h错误码定义
 */
int CommDeviceUpper::Ctrl(uint8_t cmd, void *argv, int len)
{
    FWLOG_WARN("No support Ctrl");
    return 0;
}