/**
 * @file    compute_device_save.cpp
 * @brief   存储板设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#include "compute_device_save.hpp"

#include <thread>
#include <chrono>

/**
 * @brief 构造函数
 */
ComputeDeviceSave::ComputeDeviceSave()
{
    manufacturer = "ZMVision Technology";
    model = "Save Board";
    version = "";
    sn = "";
    status = DEVICE_STATUS_UNKNOW;
    
    netManager_ = nullptr;
}

/**
 * @brief 析构函数
 */
ComputeDeviceSave::~ComputeDeviceSave()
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
int ComputeDeviceSave::Open()
{
    int ret = FW_SUCCESS;

    do {

        FWLOG_INFO("Start init compute device Save Resources.");
        auto network = network::NetServer_Save::GetInstance();
        
        // 等待初始化完成
        std::this_thread::sleep_for(std::chrono::seconds(1));

        netManager_ = network->GetTcpManager();
        if (!netManager_) {
            FWLOG_ERROR("Save Server get manager failed!");
            ret = FW_ERROR;
            status = DEVICE_STATUS_ERROR;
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
int ComputeDeviceSave::Close()
{
    FWLOG_INFO("Start release compute device Save Resources.");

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
int ComputeDeviceSave::Read(void *buf, size_t len, int timeout)
{
    FWLOG_WARN("No support Read");
    return 0;
}

/**
 * @brief Write()
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceSave::Write(void *buf, size_t len, int timeout)
{
    FWLOG_WARN("No support Write");
    return 0;
}

/**
 * @brief Ctrl()
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceSave::Ctrl(uint8_t cmd, void *argv, int len)
{
    FWLOG_WARN("No support Ctrl");
    return 0;
}