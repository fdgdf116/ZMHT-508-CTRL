/**
 * @file    compute_device_ai.cpp
 * @brief   AI板设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#include "compute_device_ai.hpp"

#include <thread>
#include <chrono>

/**
 * @brief 构造函数
 */
ComputeDeviceAI::ComputeDeviceAI()
{
    manufacturer = "ZMVision Technology";
    model = "AI Board";
    version = "";
    sn = "";
    
    netServer_ = std::make_unique<network::NetServer>();
    if (!netServer_) {
        FWLOG_ERROR("Compute device AI network::NetServer make failed!");
    }

    netManager_ = nullptr;
}

/**
 * @brief 析构函数
 */
ComputeDeviceAI::~ComputeDeviceAI()
{
    manufacturer.clear();
    model.clear();
    version.clear();
    sn.clear();
}

/**
 * @brief Open()
 */
int ComputeDeviceAI::Open()
{
    int ret = FW_SUCCESS;

    do {

        FWLOG_INFO("Start init compute device AI Resources.");
        
        if (netServer_->Init(AI_INDEX) != 0) {
            FWLOG_ERROR("AI Server init failed!");
            ret = FW_ERROR;
            break;
        }

        // 等待初始化完成
        std::this_thread::sleep_for(std::chrono::seconds(1));

        netManager_ = netServer_->GetTcpManager();
        if (!netManager_) {
            FWLOG_ERROR("AI Server get manager failed!");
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

    } while (0);

    return ret;
}


/**
 * @brief Close()
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceAI::Close()
{
    FWLOG_INFO("Start release compute device AI Resources.");

    netManager_->running = false;
    // 安全关闭TCP连接
    safe_tcp_close(netManager_);
    // 调用管理器关闭函数
    tcp_manager_close(netManager_);
}

/**
 * @brief Read()
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceAI::Read(void *buf, size_t len, int timeout)
{
    FWLOG_WARN("No support Read");
    return 0;
}

/**
 * @brief Write()
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceAI::Write(void *buf, size_t len, int timeout)
{
    FWLOG_WARN("No support Write");
    return 0;
}

/**
 * @brief Ctrl()
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceAI::Ctrl(uint8_t cmd, void *argv, int len)
{
    FWLOG_WARN("No support Ctrl");
    return 0;
}