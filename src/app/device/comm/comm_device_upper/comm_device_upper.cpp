/**
 * @file    comm_device_upper.cpp
 * @brief   上位机设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#include "comm_device_upper.hpp"

#include <thread>
#include <chrono>
#include <sstream>
#include <iomanip>
#include <functional>

#include "thread.hpp"

/**
 * @brief 构造函数
 */
CommDeviceUpper::CommDeviceUpper() : UpperMongoosePoll_(nullptr),
                                    UpperMongoosePollQuite_(true)
{
    manufacturer = "ZMVision Technology";
    model = "TeleCtrlWgt";
    version = "";
    sn = "";
    status = DEVICE_STATUS_UNKNOW;
    
    // TODO: 暂时写死，后面使用配置文件方式或宏定义
    device_.ip = "172.17.250.121";
    device_.port = "9010";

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
        /* 创建上位机Mongoose轮询线程 */
        UpperMongoosePoll_ = new std::thread(std::bind(&CommDeviceUpper::UpperMongoosePollThread, this));
        if (!UpperMongoosePoll_) {
            FWLOG_ERROR("Thread UpperMongoosePollThread create failed!");
            ret = FW_ERROR;
            break;
        } else {
            UpperMongoosePollQuite_ = false;
        }

        status = DEVICE_STATUS_NORMAL;

        FWLOG_INFO("Start init comm device upper Resources success.");

    } while (0);

    return ret;
}


/**
 * @brief Close()
 * @return 参考app_config.h错误码定义
 */
int CommDeviceUpper::Close()
{

    UpperMongoosePollQuite_ = false;
    DestoryThread(UpperMongoosePoll_);

    FWLOG_INFO("Start release compute device upper Resources success.");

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

/**
 * @brief 上位机Mongoose轮询线程
 */
void CommDeviceUpper::UpperMongoosePollThread(void)
{
    FWLOG_INFO("UpperMongoosePollThread Enter...");

    std::stringstream listenUrl;

    /* 组合URL字符串 */
    listenUrl << "tcp://" << device_.ip << ":" << device_.port;
    FWLOG_INFO("Mongoose create net: \'%s\' ", listenUrl.str().c_str());

    /* Mongoose初始化 */
    mg_mgr_init(&device_.mgr);

    /* Mongoose监听 */
    device_.connect = mg_listen(&device_.mgr, listenUrl.str().c_str(), UpperMgHandler, this);
    if (!device_.connect) {
        FWLOG_ERROR("Mongoose listen %s failed!", listenUrl.str().c_str());
        UpperMongoosePollQuite_ = true;
    }

    while (!UpperMongoosePollQuite_) {

        /* Mongoose轮询，每100ms轮询一次 */
        mg_mgr_poll(&device_.mgr, 100);
    }

    /* Mongoose释放 */
    mg_mgr_free(&device_.mgr);

    FWLOG_INFO("UpperMongoosePollThread Exit...");
}

/**
 * @brief 上位机Mongoose事件处理函数
 * @param [in] c: 连接对象句柄
 * @param [in] ev: 事件类型
 * @param [in] ev_data: 事件相关数据
 * @param [in] fn_data: 用户指针
 */
void CommDeviceUpper::UpperMgHandler(struct mg_connection *c, int ev, void *ev_data, void *fn_data)
{
    CommDeviceUpper* userPtr = (CommDeviceUpper*)fn_data;

    if (ev == MG_EV_ACCEPT) {
        /* 有客户端连接 */
        char remoteAddr[50] = {0};
        mg_straddr(c, remoteAddr, sizeof(remoteAddr));
        FWLOG_INFO("UpperMgHandler new connection accepted! Remote(%s)", remoteAddr);
    } else if (ev == MG_EV_READ) {
        /* 接收数据 */
        struct mg_str *msg = (struct mg_str *)ev_data;

#if COMM_DEVICE_UPPER_DEBUG_EN
        FWLOG_DEBUG("UpperMgHandler recv remote data:");
        FWLOG_DEBUG_HEX(msg->ptr, msg->len);
#endif

        // TODO: 数据入队，后续处理
        
    } else if (ev == MG_EV_CLOSE) {
        /* 关闭连接 */
        FWLOG_INFO("UpperMgHandler close connect");
    } else if (ev == MG_EV_ERROR) {
        /* 错误事件 */
        FWLOG_ERROR("UpperMgHandler event error:%s", (char *)ev_data);
    }
}