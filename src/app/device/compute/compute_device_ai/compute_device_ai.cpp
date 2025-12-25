/**
 * @file    compute_device_ai.cpp
 * @brief   AI板设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#include "compute_device_ai.hpp"

#include <thread>
#include <chrono>
#include <sstream>
#include <iomanip>
#include <functional>

#include "thread.hpp"

/**
 * @brief 构造函数
 */
ComputeDeviceAI::ComputeDeviceAI() : AiMongoosePoll_(nullptr),
                                    AiMongoosePollQuite_(true)
{
    manufacturer = "ZMVision Technology";
    model = "AI Board";
    version = "";
    sn = "";
    status = DEVICE_STATUS_UNKNOW;
    type = DEVICE_COMPUTE;

    // TODO: 暂时写死，后面使用配置文件方式或宏定义
    device_.ip = "172.17.215.5";
    device_.port = "9010";
    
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
    status = DEVICE_STATUS_UNKNOW;
}

/**
 * @brief Open()
 */
int ComputeDeviceAI::Open()
{
    int ret = FW_SUCCESS;

    do {

        /* 创建AI板Mongoose轮询线程 */
        AiMongoosePoll_ = new std::thread(std::bind(&ComputeDeviceAI::AiMongoosePollThread, this));
        if (!AiMongoosePoll_) {
            FWLOG_ERROR("Thread AiMongoosePollThread create failed!");
            ret = FW_ERROR;
            break;
        } else {
            AiMongoosePollQuite_ = false;
        }
       
      
        status = DEVICE_STATUS_NORMAL;

        FWLOG_INFO("Start init compute device AI Resources success.");

    } while (0);

    return ret;
}


/**
 * @brief Close()
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceAI::Close()
{
    AiMongoosePollQuite_ = true;
    DestoryThread(AiMongoosePoll_);

    FWLOG_INFO("Start release compute device AI Resources.");
    return FW_SUCCESS;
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

/**
 * @brief 写入协议数据
 * @param [in] data: 协议数据
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceAI::SetProtocolData(UpperDataProtocolType_t &data)
{
    int ret = FW_SUCCESS;

    do {
        switch (data.cmdId) {
            case AiDeviceCMDIdType_e::AI_CMD_FPGA: {

                break;
            }

            case AiDeviceCMDIdType_e::AI_CMD_AI: {

                break;
            }

            case AiDeviceCMDIdType_e::AI_CMD_START_DETECT:
            case AiDeviceCMDIdType_e::AI_CMD_IMAGE_TRANS:
            case AiDeviceCMDIdType_e::AI_CMD_STATUS_GET: {
                /* 原始数据透传 */
                if (!mg_send(device_.connect, data.frame.data(), data.frame.size())) {
                    FWLOG_ERROR("Ai device mg_send failed!");
                    ret = FW_ERROR;
                } else {
                    ret = FW_SUCCESS;
                }
                break;
            }

            default: {
                FWLOG_ERROR("Invalid cmd Id:%d", data.cmdId);
                ret = FW_ERROR;
                break;
            }

        }
    } while (0);

    return ret;
}


/**
 * @brief AI板Mongoose轮询线程
 */
void ComputeDeviceAI::AiMongoosePollThread(void)
{
    FWLOG_INFO("UpperMongoosePollThread Enter...");

    std::stringstream listenUrl;

    /* 组合URL字符串 */
    listenUrl << "tcp://" << device_.ip << ":" << device_.port;
    FWLOG_INFO("Mongoose create net: \'%s\' ", listenUrl.str().c_str());

    device_.connState = CONN_STATE_DISCONNECTED;

    /* Mongoose初始化 */
    mg_mgr_init(&device_.mgr);

    const int reconnectInterval = 5000; // 重连间隔5s
    uint64_t lastTime = 0;
    uint64_t currentTime = 0;

    while (!AiMongoosePollQuite_)
    {
        currentTime = mg_millis();

        switch (device_.connState) {
            case CONN_STATE_DISCONNECTED: {
                
                /* 间隔5s重新发起连接 */
                if (currentTime - lastTime > reconnectInterval) {
                    FWLOG_INFO("Preparing to connect :%s", listenUrl.str().c_str());

                    /* Mongoose连接 */
                    device_.connect = mg_connect(&device_.mgr, listenUrl.str().c_str(), AiMgHandler, this);
                    if (!device_.connect) {
                        FWLOG_WARN("Mongoose connect %s failed!", listenUrl.str().c_str());
                        lastTime = currentTime;
                    } else {
                        FWLOG_INFO("Mongoose wait connect initiated!");
                        device_.connState = CONN_STATE_CONNECTING;
                        lastTime = currentTime;
                    }
                }
                break;
            }

            case CONN_STATE_CONNECTING: {
                /* 连接超时，重新连接 */
                if (currentTime - lastTime > 5000) {
                    FWLOG_WARN("Mongoose connection timeout!");
                    device_.connState = CONN_STATE_RECONNECTING;
                }
                break;
            }

            case CONN_STATE_CONNECTED: {
                break;
            }

            case CONN_STATE_RECONNECTING: {
                /* 间隔5s重新发起重新连接 */
                if (currentTime - lastTime > reconnectInterval) {
                    device_.connState = CONN_STATE_DISCONNECTED;
                }
                break;
            }
        }
        
        /* Mongoose轮询，每100ms轮询一次 */
        mg_mgr_poll(&device_.mgr, 100);
    }

    /* Mongoose释放 */
    mg_mgr_free(&device_.mgr);


    FWLOG_INFO("UpperMongoosePollThread Exit...");
}


/**
 * @brief AI板Mongoose事件处理函数
 * @param [in] c: 连接对象句柄
 * @param [in] ev: 事件类型
 * @param [in] ev_data: 事件相关数据
 * @param [in] fn_data: 用户指针
 */
void ComputeDeviceAI::AiMgHandler(struct mg_connection *c, int ev, void *ev_data, void *fn_data)
{
   ComputeDeviceAI* userPtr = (ComputeDeviceAI*)fn_data;

    if (ev == MG_EV_CONNECT) {

        /* 连接到服务端 */
        char remoteAddr[50] = {0};
        mg_straddr(c, remoteAddr, sizeof(remoteAddr));
        FWLOG_INFO("AiMgHandler new connection connect! Remote(%s)", remoteAddr);

        /* 设置下连接状态 */
        userPtr->device_.connState = CONN_STATE_CONNECTED;

    } else if (ev == MG_EV_READ) {
        /* 接收数据 */
        struct mg_str *msg = (struct mg_str *)ev_data;
        FWLOG_INFO_HEX(msg->ptr, msg->len);



            

    } else if (ev == MG_EV_CLOSE) {
        userPtr->device_.connState = CONN_STATE_RECONNECTING;
    } else if (ev == MG_EV_ERROR) {
        userPtr->device_.connState = CONN_STATE_RECONNECTING;
    }
}