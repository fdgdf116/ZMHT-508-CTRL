/**
 * @file    sensor_device_geosun.cpp
 * @brief   际上导航传感器设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */


#include "sensor_device_geosun.hpp"
#include "thread.hpp"

#include <functional>
#include <sstream>



/**
 * @brief 构造函数
 */
SensorDeviceGeosun::SensorDeviceGeosun() : GeosunMongoosePoll_(nullptr), 
                                        GeosunMongoosePollQuite_(true)
{
    manufacturer = "Geosun";
    model = "gSpin310";
    version = "";
    sn = "";
    type = DEVICE_SENOR;

    // TODO: 暂时写死，后面使用配置文件方式或宏定义
    device_.ip = "0.0.0.0";
    device_.port = "8080";

}

/**
 * @brief 析构函数
 */
SensorDeviceGeosun::~SensorDeviceGeosun()
{
    manufacturer.clear();
    model.clear();
    version.clear();
    sn.clear();
    type = DEVICE_UNKNOW;
}

/**
 * @brief Open()
 * @return 参考app_config.h错误码定义
 */
int SensorDeviceGeosun::Open() 
{ 
    int ret = FW_SUCCESS;
    
    do {
        /* 创建Geosun Mongoose轮询线程 */
        GeosunMongoosePoll_ = new std::thread(std::bind(&SensorDeviceGeosun::GeosunMongoosePollThread, this));
        if (!GeosunMongoosePoll_) {
            FWLOG_ERROR("Thread GeosunMongoosePollThread create failed!");
            ret = FW_ERROR;
            break;
        } else {
            GeosunMongoosePollQuite_ = false;
        }

        FWLOG_INFO("Start init comm device geosun Resources success.");

    } while (0);

    return ret;
}

/**
 * @brief Close()
 * @return 参考app_config.h错误码定义
 */
int SensorDeviceGeosun::Close()  
{ 
    GeosunMongoosePollQuite_ = true;
    DestoryThread(GeosunMongoosePoll_);
    FWLOG_INFO("Start release compute device geosun Resources success.");
    return FW_SUCCESS;
}


/**
 * @brief Read()
 * @param [out] buf: 读取数据缓冲区
 * @param [in] len: 缓冲区大小
 * @return 参考app_config.h错误码定义
 */
int SensorDeviceGeosun::Read(void *buf, size_t len, int timeout)
{
    FWLOG_WARN("No support Read");
    return 0;
}

/**
 * @brief Write()
 * @param [in] buf: 写入数据缓冲区
 * @param [in] len: 缓冲区大小
 * @return 参考app_config.h错误码定义
 */
int SensorDeviceGeosun::Write(void *buf, size_t len, int timeout)
{
    FWLOG_WARN("No support Write");
    return 0;
}

/**
 * @brief Ctrl()
 * @return 参考app_config.h错误码定义
 */
int SensorDeviceGeosun::Ctrl(uint8_t cmd, void *argv, int len)
{
    FWLOG_WARN("No support Ctrl");
    return 0;
}


/**
 * @brief Geosun Mongoose轮询线程
 */
void SensorDeviceGeosun::GeosunMongoosePollThread(void)
{

    FWLOG_INFO("GeosunMongoosePollThread Enter...");

    std::stringstream listenUrl;

    /* 组合URL字符串 */
    listenUrl << "tcp://" << device_.ip << ":" << device_.port;
    FWLOG_INFO("Mongoose create net: \'%s\' ", listenUrl.str().c_str());

    /* Mongoose初始化 */
    mg_mgr_init(&device_.mgr);

    /* Mongoose监听 */
    device_.connect = mg_listen(&device_.mgr, listenUrl.str().c_str(), GeosunMgHandler, this);
    if (!device_.connect) {
        FWLOG_ERROR("Mongoose listen %s failed!", listenUrl.str().c_str());
        GeosunMongoosePollQuite_ = true;
    }


    while (!GeosunMongoosePollQuite_) {

        /* Mongoose轮询，每100ms轮询一次 */
        mg_mgr_poll(&device_.mgr, 100);
    }

    /* Mongoose释放 */
    mg_mgr_free(&device_.mgr);

    FWLOG_INFO("GeosunMongoosePollThread Exit...");

}


/**
 * @brief POS Mongoose事件处理函数
 * @param [in] c: 连接对象句柄
 * @param [in] ev: 事件类型
 * @param [in] ev_data: 事件相关数据
 * @param [in] fn_data: 用户指针
 */
void SensorDeviceGeosun::GeosunMgHandler(struct mg_connection *c, int ev, void *ev_data, void *fn_data)
{
    SensorDeviceGeosun* userPtr = (SensorDeviceGeosun*)fn_data;

    if (ev == MG_EV_ACCEPT) {
        /* 有客户端连接 */
        char remoteAddr[50] = {0};
        mg_straddr(c, remoteAddr, sizeof(remoteAddr));
        FWLOG_INFO("GeosunMgHandler new connection accepted! Remote(%s)", remoteAddr);

        /* 设置下对端连接句柄，用于外部线程发送 */
        userPtr->device_.peerConnect = c;

    } else if (ev == MG_EV_READ) {
        /* 接收数据 */
        struct mg_str *msg = (struct mg_str *)ev_data;

        // 分包数量
        int packetNum = (msg->len + GEOSUN_RAW_DATA_BUF_SIZE - 1) / GEOSUN_RAW_DATA_BUF_SIZE;

        GeosunDataType_t data = {0};

        /* 分包入队 */
        for (int i = 0; i < packetNum; i++) {
            // 原始数据偏移位置
            size_t pos = i * GEOSUN_RAW_DATA_BUF_SIZE;

            if (i == (packetNum - 1)) {
                // 最后一包长度
                size_t lastPacketLen = msg->len - pos;

                memcpy(data.rawData, msg->ptr + pos, lastPacketLen);
                data.len = lastPacketLen;
            } else {

                memcpy(data.rawData, msg->ptr + pos, GEOSUN_RAW_DATA_BUF_SIZE);
                data.len = GEOSUN_RAW_DATA_BUF_SIZE;
            }
#if 0
            if (userPtr->rawDataQueue_) {
                userPtr->rawDataQueue_->push_back(data);
            } else {
                FWLOG_ERROR("UpperMgHandler push back failed, rawDataQueue is nullptr!");
            }
#endif
        }

    } else if (ev == MG_EV_CLOSE) {
        /* 关闭连接 */
        FWLOG_INFO("GeosunMgHandler close connect");
    } else if (ev == MG_EV_ERROR) {
        /* 错误事件 */
        FWLOG_ERROR("GeosunMgHandler event error:%s", (char *)ev_data);
    }
}



