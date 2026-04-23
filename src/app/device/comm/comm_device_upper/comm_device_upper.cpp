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
#include "work_manager.hpp"
#include "net_tools.hpp"

#include "config_manager.hpp"

/**
 * @brief 构造函数
 */
CommDeviceUpper::CommDeviceUpper() : UpperMongoosePoll_(nullptr),
                                    UpperMongoosePollQuite_(true),
                                    UpperDataParse_(nullptr),
                                    UpperDataParseQuite_(true),
                                    UpperAiFlushThread_(nullptr),
                                    UpperAiFlushQuite_(true),
                                    UpperDmaFlushThread_(nullptr),
                                    UpperDmaFlushQuite_(true)
{
    manufacturer = "ZMVision Technology";
    model = "TeleCtrlWgt";
    version = "";
    sn = "";
    status = DEVICE_STATUS_UNKNOW;

    rawDataQueue_ = std::make_unique<BlockQueue<UpperDataType_t>>(UPPER_RAW_DATA_QUEUE_SIZE);
    if (!rawDataQueue_) {
        FWLOG_ERROR("rawDataQueue_ make failed!");
    }

    rawDataParseVector_ = std::make_unique<std::vector<char>>();
    if (!rawDataParseVector_) {
        FWLOG_ERROR("rawDataParseVector_ make failed!");
    }
    rawDataParseVector_->reserve(UPPER_RAW_DATA_PARSE_VECTOR_SIZE);

    dmaSendQueue_ = std::make_unique<BlockQueue<std::vector<uint8_t>>>(UPPER_DMA_DATA_QUEUE_SIZE);
    if (!dmaSendQueue_) {
        FWLOG_ERROR("dmaSendQueue_ make failed!");
    }

    aiSendQueue_ = std::make_unique<BlockQueue<UpperAiDataType_t>>(UPPER_AI_DATA_QUEUE_SIZE);
    if (!aiSendQueue_) {
        FWLOG_ERROR("aiSendQueue_ make failed!");
    }

    cmdSendQueue_ = std::make_unique<BlockQueue<std::vector<uint8_t>>>(UPPER_CMD_DATA_QUEUE_SIZE);
    if (!cmdSendQueue_) {
        FWLOG_ERROR("cmdSendQueue_ make failed!");
    }

    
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
    NetConfigType_t netConfig;
    
    do {

        /* 读取配置信息 */
        ret = ConfigManager::ReadNetConfig(netConfig);
        if (ret != FW_SUCCESS) {
            FWLOG_ERROR("Cannot read net config info!");
            ret = FW_ERROR;
            break;
        }

        /* 获取主机IP，用于创建TCP server */
        std::string hostIp = "";
        ret = GetIpAddrForInterface(netConfig.upper.NIC.c_str(), hostIp);
        if (ret != FW_SUCCESS) {
            FWLOG_ERROR("Get host ip failed, from %s interface!", HOST_NET_INTERFACE_NAME);
            ret = FW_ERROR;
            break;
        } else {
            device_.ip                          = hostIp;
            device_.cmdConfig.port              = netConfig.upper.ListenCmdPort;
            device_.aiDataConfig.port           = netConfig.upper.ListenAiDataPort;
            device_.interfaceDataConfig.port    = netConfig.upper.ListenInterfaceDataPort;
        }

        /* 创建上位机Mongoose轮询线程 */
        UpperMongoosePoll_ = new std::thread(std::bind(&CommDeviceUpper::UpperMongoosePollThread, this));
        if (!UpperMongoosePoll_) {
            FWLOG_ERROR("Thread UpperMongoosePollThread create failed!");
            ret = FW_ERROR;
            break;
        } else {
            UpperMongoosePollQuite_ = false;
        }

        /* 创建上位机数据解析线程 */
        UpperDataParse_ = new std::thread(std::bind(&CommDeviceUpper::UpperDataParseThread, this));
        if (!UpperDataParse_) {
            FWLOG_ERROR("Thread UpperDataParseThread create failed!");
            ret = FW_ERROR;
            break;
        } else {
            UpperDataParseQuite_ = false;
        }

        /* 创建AI队列刷新线程 */
        UpperAiFlushThread_ = new std::thread(std::bind(&CommDeviceUpper::UpperAiQueueFlushThread, this));
        if (!UpperAiFlushThread_) {
            FWLOG_ERROR("Thread UpperAiQueueFlushThread create failed!");
            ret = FW_ERROR;
            break;
        } else {
            UpperAiFlushQuite_ = false;
        }

        /* 创建DMA队列刷新线程 */
        UpperDmaFlushThread_ = new std::thread(std::bind(&CommDeviceUpper::UpperDmaQueueFlushThread, this));
        if (!UpperDmaFlushThread_) {
            FWLOG_ERROR("Thread UpperDmaQueueFlushThread create failed!");
            ret = FW_ERROR;
            break;
        } else {
            UpperDmaFlushQuite_ = false;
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

    UpperMongoosePollQuite_ = true;
    UpperDataParseQuite_ = true;
    UpperAiFlushQuite_ = true;
    UpperDmaFlushQuite_ = true;
    DestoryThread(UpperMongoosePoll_);
    DestoryThread(UpperDataParse_);
    DestoryThread(UpperAiFlushThread_);
    DestoryThread(UpperDmaFlushThread_);

    FWLOG_INFO("Start release compute device upper Resources success.");

    return FW_SUCCESS;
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
    int ret = FW_SUCCESS;

    do {

        switch (cmd) {
            case COMM_DEVICE_CMD_CLEAR_DMA_SEND_QUE: {
                FWLOG_INFO("The Ctrl clear dma send queue.");
                this->dmaSendQueue_->clear();
                break;
            }

            default: {
                FWLOG_ERROR("No support ctrl cmd:%d", cmd);
                ret = FW_ERROR;
                break;
            }
        }

    } while (0);

    return ret;
}

/**
 * @brief 写入协议数据
 * @param [in] data: 协议数据
 * @return 参考app_config.h错误码定义
 */
int CommDeviceUpper::SetProtocolData(UpperDataProtocolType_t &data)
{

    if (!device_.cmdConfig.peerConnect) {
        return FW_ERROR;
    }

    if (data.frame.empty()) {
        return FW_ERROR;
    }

    if (cmdSendQueue_->full()) {
        std::vector<uint8_t> temp;
        cmdSendQueue_->wait(temp);
        FWLOG_WARN("Cmd data send queue full, drop packet!");
    }

    cmdSendQueue_->push_back(std::move(data.frame));

    // 唤醒 Mongoose 线程处理队列
    if (device_.cmdConfig.wakeupConn_ != nullptr) {
        mg_mgr_wakeup(device_.cmdConfig.wakeupConn_);
    }

    return FW_SUCCESS;
}

/**
 * @brief 写入协议DMA数据
 * @param [in] data: 协议数据
 * @return 参考app_config.h错误码定义
 */
int CommDeviceUpper::SetProtocolDataDma(UpperDataProtocolType_t &data)
{
    static int overflowCnt = 0;

    if (!device_.interfaceDataConfig.peerConnect) {
        return FW_ERROR;
    }

    if (data.dmaData.dmaDataAddr == nullptr || data.dmaData.dmaDataLen == 0) {
        return FW_ERROR;
    }

    if (dmaSendQueue_->full()) {
        overflowCnt ++;
        return FW_SUCCESS;
    }


    if (overflowCnt) {
        FWLOG_ERROR("DMA send queue overflow %d packet!", overflowCnt);
        overflowCnt = 0;
    }

    std::vector<uint8_t> buffer(data.dmaData.dmaDataLen);
    memcpy(buffer.data(), data.dmaData.dmaDataAddr, data.dmaData.dmaDataLen);


    dmaSendQueue_->push_back(std::move(buffer));

    // 唤醒 Mongoose 线程处理队列
    if (device_.interfaceDataConfig.wakeupConn_ != nullptr) {
        mg_mgr_wakeup(device_.interfaceDataConfig.wakeupConn_);
    }

    return FW_SUCCESS;
}

/**
 * @brief 写入协议AI切片数据
 * @param [in] data: 协议数据
 * @return 参考app_config.h错误码定义
 */
int CommDeviceUpper::SetProtocolDataAiSlice(UpperDataProtocolType_t &data)
{

    static int overflowCnt = 0;

    if (!device_.aiDataConfig.peerConnect) {
        return FW_ERROR;
    }

    if (data.frame.empty()) {
        return FW_ERROR;
    }

    int packetNum = (data.frame.size() + UPPER_AI_DATA_BUF_SIZE - 1) / UPPER_AI_DATA_BUF_SIZE;

    if ((UPPER_AI_DATA_QUEUE_SIZE - aiSendQueue_->size()) < packetNum) {
        std::vector<uint8_t>().swap(data.frame);
        overflowCnt ++;
        
        return FW_SUCCESS;
    }

    if (overflowCnt) {
        FWLOG_WARN("Ai send queue overflow %d packet!", overflowCnt);
        overflowCnt = 0;
    }


    UpperAiDataType_t aiData = {0};

    /* 分包入队 */
    for (int i = 0; i < packetNum; i++) {
        // 原始数据偏移位置
        size_t pos = i * UPPER_AI_DATA_BUF_SIZE;

        if (i == (packetNum - 1)) {
            // 最后一包长度
            size_t lastPacketLen = data.frame.size() - pos;

            memcpy(aiData.aiData, data.frame.data() + pos, lastPacketLen);
            aiData.len = lastPacketLen;
        } else {

            memcpy(aiData.aiData, data.frame.data() + pos, UPPER_AI_DATA_BUF_SIZE);
            aiData.len = UPPER_AI_DATA_BUF_SIZE;
        }

        aiSendQueue_->push_back(aiData);

    }

    // 唤醒 Mongoose 线程处理队列
    if (device_.aiDataConfig.wakeupConn_ != nullptr) {
        mg_mgr_wakeup(device_.aiDataConfig.wakeupConn_);
    }

    return FW_SUCCESS;
}


/**
 * @brief 上位机Mongoose轮询线程
 */
void CommDeviceUpper::UpperMongoosePollThread(void)
{
    FWLOG_INFO("UpperMongoosePollThread Enter...");

    std::stringstream listenUrlCmd;
    std::stringstream listenUrlAiData;
    std::stringstream listenUrlInterfaceData;

    /* 组合URL字符串 */
    listenUrlCmd << "tcp://" << device_.ip << ":" << device_.cmdConfig.port;
    FWLOG_INFO("Mongoose create net: \'%s\' ", listenUrlCmd.str().c_str());

    listenUrlAiData << "tcp://" << device_.ip << ":" << device_.aiDataConfig.port;
    FWLOG_INFO("Mongoose create net: \'%s\' ", listenUrlAiData.str().c_str());

    listenUrlInterfaceData << "tcp://" << device_.ip << ":" << device_.interfaceDataConfig.port;
    FWLOG_INFO("Mongoose create net: \'%s\' ", listenUrlInterfaceData.str().c_str());


    /* Mongoose初始化 */
    mg_mgr_init(&device_.mgr);

    /* 创建 AI 数据 wakeup 管道 */
    device_.aiDataConfig.wakeupConn_ = mg_mkpipe(&device_.mgr, UpperAiWakeupHandler, this);
    if (!device_.aiDataConfig.wakeupConn_) {
        FWLOG_ERROR("Failed to create AI wakeup pipe");
    } else {
        FWLOG_INFO("AI wakeup pipe created successfully");
    }

    /* 创建 DMA 数据 wakeup 管道 */
    device_.interfaceDataConfig.wakeupConn_ = mg_mkpipe(&device_.mgr, UpperDmaWakeupHandler, this);
    if (!device_.interfaceDataConfig.wakeupConn_) {
        FWLOG_ERROR("Failed to create DMA wakeup pipe");
    } else {
        FWLOG_INFO("DMA wakeup pipe created successfully");
    }

    /* 创建 命令 数据 wakeup 管道 */
    device_.cmdConfig.wakeupConn_ = mg_mkpipe(&device_.mgr, UpperCmdWakeupHandler, this);
    if (!device_.cmdConfig.wakeupConn_) {
        FWLOG_ERROR("Failed to create CMD wakeup pipe");
    } else {
        FWLOG_INFO("CMD wakeup pipe created successfully");
    }

    /* Mongoose监听 */
    device_.cmdConfig.connect = mg_listen(&device_.mgr, listenUrlCmd.str().c_str(), UpperCmdMgHandler, this);
    if (!device_.cmdConfig.connect) {
        FWLOG_ERROR("Mongoose listen %s failed!", listenUrlCmd.str().c_str());
        UpperMongoosePollQuite_ = true;
    }

    device_.aiDataConfig.connect = mg_listen(&device_.mgr, listenUrlAiData.str().c_str(), UpperAiMgHandler, this);
    if (!device_.aiDataConfig.connect) {
        FWLOG_ERROR("Mongoose listen %s failed!", listenUrlAiData.str().c_str());
        UpperMongoosePollQuite_ = true;
    }

    device_.interfaceDataConfig.connect = mg_listen(&device_.mgr, listenUrlInterfaceData.str().c_str(), UpperInterfaceDataMgHandler, this);
    if (!device_.interfaceDataConfig.connect) {
        FWLOG_ERROR("Mongoose listen %s failed!", listenUrlInterfaceData.str().c_str());
        UpperMongoosePollQuite_ = true;
    }


    while (!UpperMongoosePollQuite_) {

        /* Mongoose轮询，每100ms轮询一次 */
        mg_mgr_poll(&device_.mgr, 10);
    }

    /* Mongoose释放 */
    mg_mgr_free(&device_.mgr);

    FWLOG_INFO("UpperMongoosePollThread Exit...");
}

/**
 * @brief AI队列刷新线程
 */
void CommDeviceUpper::UpperAiQueueFlushThread(void)
{
    FWLOG_INFO("UpperAiQueueFlushThread Enter...");

    using namespace std::chrono_literals;

    while (!UpperAiFlushQuite_) {
        if (aiSendQueue_ && !aiSendQueue_->empty() &&
            device_.aiDataConfig.wakeupConn_ != nullptr &&
            device_.aiDataConfig.peerConnect != nullptr) {
            mg_mgr_wakeup(device_.aiDataConfig.wakeupConn_);
            std::this_thread::sleep_for(100ms);
            continue;
        }

        std::this_thread::sleep_for(100ms);
    }

    FWLOG_INFO("UpperAiQueueFlushThread Exit...");
}

/**
 * @brief DMA队列刷新线程
 */
void CommDeviceUpper::UpperDmaQueueFlushThread(void)
{
    FWLOG_INFO("UpperDmaQueueFlushThread Enter...");

    using namespace std::chrono_literals;

    while (!UpperDmaFlushQuite_) {
        if (dmaSendQueue_ && !dmaSendQueue_->empty() &&
            device_.interfaceDataConfig.wakeupConn_ != nullptr &&
            device_.interfaceDataConfig.peerConnect != nullptr) {
            mg_mgr_wakeup(device_.interfaceDataConfig.wakeupConn_);
            std::this_thread::sleep_for(100ms);
            continue;
        }

        std::this_thread::sleep_for(100ms);
    }

    FWLOG_INFO("UpperDmaQueueFlushThread Exit...");
}

/**
 * @brief 上位机Mongoose命令端口事件处理函数
 * @param [in] c: 连接对象句柄
 * @param [in] ev: 事件类型
 * @param [in] ev_data: 事件相关数据
 * @param [in] fn_data: 用户指针
 */
void CommDeviceUpper::UpperCmdMgHandler(struct mg_connection *c, int ev, void *ev_data, void *fn_data)
{
    CommDeviceUpper* userPtr = (CommDeviceUpper*)fn_data;

    if (ev == MG_EV_ACCEPT) {
        /* 有客户端连接 */
        char remoteAddr[50] = {0};
        mg_straddr(c, remoteAddr, sizeof(remoteAddr));
        FWLOG_INFO("UpperMgHandler cmd port new connection accepted! Remote(%s)", remoteAddr);

        /* 设置下对端连接句柄，用于外部线程发送 */
        userPtr->device_.cmdConfig.peerConnect = c;

    } else if (ev == MG_EV_READ) {
        /* 接收数据 */
        struct mg_str *msg = (struct mg_str *)ev_data;

        // 分包数量
        int packetNum = (msg->len + UPPER_RAW_DATA_BUF_SIZE - 1) / UPPER_RAW_DATA_BUF_SIZE;

        UpperDataType_t data = {0};

        /* 分包入队 */
        for (int i = 0; i < packetNum; i++) {
            // 原始数据偏移位置
            size_t pos = i * UPPER_RAW_DATA_BUF_SIZE;

            if (i == (packetNum - 1)) {
                // 最后一包长度
                size_t lastPacketLen = msg->len - pos;

                memcpy(data.rawData, msg->ptr + pos, lastPacketLen);
                data.len = lastPacketLen;
            } else {

                memcpy(data.rawData, msg->ptr + pos, UPPER_RAW_DATA_BUF_SIZE);
                data.len = UPPER_RAW_DATA_BUF_SIZE;
            }

            if (userPtr->rawDataQueue_) {
                userPtr->rawDataQueue_->push_back(data);
            } else {
                FWLOG_ERROR("UpperMgHandler push back failed, rawDataQueue is nullptr!");
            }
        }

        mg_iobuf_del(&c->recv, 0, msg->len);
    } else if (ev == MG_EV_CLOSE) {
        /* 关闭连接 */
        FWLOG_INFO("UpperMgHandler close connect");
        userPtr->device_.cmdConfig.peerConnect = nullptr;
    } else if (ev == MG_EV_ERROR) {
        /* 错误事件 */
        FWLOG_ERROR("UpperMgHandler event error:%s", (char *)ev_data);
        userPtr->device_.cmdConfig.peerConnect = nullptr;
    }
}


/**
 * @brief 上位机Mongoose AI数据wakeup事件处理函数
 * @param [in] c: 连接对象句柄
 * @param [in] ev: 事件类型
 * @param [in] ev_data: 事件相关数据
 * @param [in] fn_data: 用户指针
 */
void CommDeviceUpper::UpperAiWakeupHandler(struct mg_connection *c, int ev, void *ev_data, void *fn_data)
{
    CommDeviceUpper* userPtr = (CommDeviceUpper*)fn_data;

    if (ev == MG_EV_READ) {
        // 收到 wakeup 信号，从队列中取数据并发送
        const size_t MAX_PACKETS_PER_WAKEUP = 10;  // 每次 wakeup 最多处理 N 个数据包
        const size_t MAX_SEND_SIZE = 25 * 1024 * 1024;  // 25MB

        int count = 0;

        if (c->recv.len > 0) {
            mg_iobuf_del(&c->recv, 0, c->recv.len);
        }

        while (count < MAX_PACKETS_PER_WAKEUP && !userPtr->aiSendQueue_->empty()) {
            // 检查连接是否有效
            if (userPtr->device_.aiDataConfig.peerConnect == nullptr) {
                break;
            }

            // 检查缓冲区是否已满
            if (userPtr->device_.aiDataConfig.peerConnect->send.len >= MAX_SEND_SIZE) {
                break;
            }

            UpperAiDataType_t dataToSend;
            userPtr->aiSendQueue_->wait(dataToSend);

            mg_send(userPtr->device_.aiDataConfig.peerConnect, dataToSend.aiData, dataToSend.len);

            count++;
        }
    } else if (ev == MG_EV_CLOSE) {
        // wakeup 管道关闭
        userPtr->device_.aiDataConfig.wakeupConn_ = nullptr;
    }
}


/**
 * @brief 上位机Mongoose DMA数据wakeup事件处理函数
 * @param [in] c: 连接对象句柄
 * @param [in] ev: 事件类型
 * @param [in] ev_data: 事件相关数据
 * @param [in] fn_data: 用户指针
 */
void CommDeviceUpper::UpperDmaWakeupHandler(struct mg_connection *c, int ev, void *ev_data, void *fn_data)
{
    CommDeviceUpper* userPtr = (CommDeviceUpper*)fn_data;

    if (ev == MG_EV_READ) {
        // 收到 wakeup 信号，从队列中取数据并发送
        const size_t MAX_PACKETS_PER_WAKEUP = 10;  // 每次 wakeup 最多处理 N 个数据包
        const size_t MAX_SEND_SIZE = 25 * 1024 * 1024;  // 25MB

        int count = 0;

        if (c->recv.len > 0) {
            mg_iobuf_del(&c->recv, 0, c->recv.len);
        }

        while (count < MAX_PACKETS_PER_WAKEUP && !userPtr->dmaSendQueue_->empty()) {
            // 检查连接是否有效
            if (userPtr->device_.interfaceDataConfig.peerConnect == nullptr) {
                break;
            }

            // 检查缓冲区是否已满
            if (userPtr->device_.interfaceDataConfig.peerConnect->send.len >= MAX_SEND_SIZE) {
                break;
            }

            std::vector<uint8_t> dataToSend;
            userPtr->dmaSendQueue_->wait(dataToSend);

            mg_send(userPtr->device_.interfaceDataConfig.peerConnect, dataToSend.data(), dataToSend.size());

            count++;
        }
    } else if (ev == MG_EV_CLOSE) {
        // wakeup 管道关闭
        userPtr->device_.interfaceDataConfig.wakeupConn_ = nullptr;
    }
}


/**
 * @brief 上位机Mongoose AI切片数据端口事件处理函数
 * @param [in] c: 连接对象句柄
 * @param [in] ev: 事件类型
 * @param [in] ev_data: 事件相关数据
 * @param [in] fn_data: 用户指针
 */
void CommDeviceUpper::UpperAiMgHandler(struct mg_connection *c, int ev, void *ev_data, void *fn_data)
{
    CommDeviceUpper* userPtr = (CommDeviceUpper*)fn_data;

    if (ev == MG_EV_ACCEPT) {
        /* 有客户端连接 */
        char remoteAddr[50] = {0};
        mg_straddr(c, remoteAddr, sizeof(remoteAddr));
        FWLOG_INFO("UpperMgHandler ai data port new connection accepted! Remote(%s)", remoteAddr);

        /* 设置下对端连接句柄，用于外部线程发送 */
        userPtr->device_.aiDataConfig.peerConnect = c;

    } else if (ev == MG_EV_READ) {

        /* 暂时不对数据端口接收进行处理 */

    } else if (ev == MG_EV_CLOSE) {
        /* 关闭连接 */
        FWLOG_INFO("UpperMgHandler close connect");
        userPtr->device_.aiDataConfig.peerConnect = nullptr;
        userPtr->aiSendQueue_->clear();
    } else if (ev == MG_EV_ERROR) {
        /* 错误事件 */
        FWLOG_ERROR("UpperMgHandler event error:%s", (char *)ev_data);
        userPtr->device_.aiDataConfig.peerConnect = nullptr;
        userPtr->aiSendQueue_->clear();
    }
}

/**
 * @brief 上位机Mongoose 命令数据wakeup事件处理函数
 * @param [in] c: 连接对象句柄
 * @param [in] ev: 事件类型
 * @param [in] ev_data: 事件相关数据
 * @param [in] fn_data: 用户指针
 */
void CommDeviceUpper::UpperCmdWakeupHandler(struct mg_connection *c, int ev, void *ev_data, void *fn_data)
{
    CommDeviceUpper* userPtr = (CommDeviceUpper*)fn_data;

    if (ev == MG_EV_READ) {
        // 收到 wakeup 信号，从队列中取数据并发送
        const size_t MAX_PACKETS_PER_WAKEUP = 10;  // 每次 wakeup 最多处理 N 个数据包
        const size_t MAX_SEND_SIZE = 1 * 1024 * 1024;  // 1MB

        if (c->recv.len > 0) {
            mg_iobuf_del(&c->recv, 0, c->recv.len);
        }

        int count = 0;
        while (count < MAX_PACKETS_PER_WAKEUP && !userPtr->cmdSendQueue_->empty()) {
            // 检查连接是否有效
            if (userPtr->device_.cmdConfig.peerConnect == nullptr) {
                break;
            }

            // 检查缓冲区是否已满
            if (userPtr->device_.cmdConfig.peerConnect->send.len >= MAX_SEND_SIZE) {
                break;
            }

            std::vector<uint8_t> dataToSend;
            userPtr->cmdSendQueue_->wait(dataToSend);

            mg_send(userPtr->device_.cmdConfig.peerConnect, dataToSend.data(), dataToSend.size());

            count++;
        }
    } else if (ev == MG_EV_CLOSE) {
        // wakeup 管道关闭
        userPtr->device_.cmdConfig.wakeupConn_ = nullptr;
    }
}



/**
 * @brief 上位机Mongoose数据端口事件处理函数
 * @param [in] c: 连接对象句柄
 * @param [in] ev: 事件类型
 * @param [in] ev_data: 事件相关数据
 * @param [in] fn_data: 用户指针
 */
void CommDeviceUpper::UpperInterfaceDataMgHandler(struct mg_connection *c, int ev, void *ev_data, void *fn_data)
{
    CommDeviceUpper* userPtr = (CommDeviceUpper*)fn_data;

    if (ev == MG_EV_ACCEPT) {
        /* 有客户端连接 */
        char remoteAddr[50] = {0};
        mg_straddr(c, remoteAddr, sizeof(remoteAddr));
        FWLOG_INFO("UpperMgHandler interface data port new connection accepted! Remote(%s)", remoteAddr);

        /* 设置下对端连接句柄，用于外部线程发送 */
        userPtr->device_.interfaceDataConfig.peerConnect = c;

    } else if (ev == MG_EV_READ) {

        /* 暂时不对数据端口接收进行处理 */

    } else if (ev == MG_EV_CLOSE) {
        /* 关闭连接 */
        FWLOG_INFO("UpperMgHandler close connect");
        userPtr->device_.interfaceDataConfig.peerConnect = nullptr;
        userPtr->dmaSendQueue_->clear();
    } else if (ev == MG_EV_ERROR) {
        /* 错误事件 */
        FWLOG_INFO("UpperMgHandler close connect");
    
        // 1. 停止入队标志
        userPtr->device_.interfaceDataConfig.peerConnect = nullptr;
        userPtr->dmaSendQueue_->clear();
    }
}


/**
 * @brief 上位机数据解析线程
 */
void CommDeviceUpper::UpperDataParseThread(void)
{
    FWLOG_INFO("UpperDataParseThread Enter...");

    UpperDataType_t tmpData = {0};
    bool ret = false;

    UpperDataProtocolType_t protocolData = {0};


    while (!UpperDataParseQuite_)
    {
        /* 获取一次原始数据 */
        if (!rawDataQueue_->wait_for(tmpData, 100)) {
            continue;
        } 


        /* 原始数据追加写入缓冲 */
        rawDataParseVector_->insert(rawDataParseVector_->end(), tmpData.rawData, tmpData.rawData + tmpData.len);
#if COMM_DEVICE_UPPER_DEBUG_EN
        FWLOG_DEBUG_HEX(rawDataParseVector_->data(), rawDataParseVector_->size());
#endif


        while (FindOnePacketData(protocolData.frame))
        {
            try {
                protocolData.head = (protocolData.frame[0] << 8) | protocolData.frame[1];
                protocolData.count = (protocolData.frame[2] << 8) | protocolData.frame[3];
                protocolData.len = protocolData.frame[4];
                protocolData.devId = protocolData.frame[5];
                protocolData.cmdId = (protocolData.frame[6] << 8) | protocolData.frame[7];
                protocolData.checkSum = protocolData.frame.back();

#if COMM_DEVICE_UPPER_DEBUG_EN
                FWLOG_INFO("Head    :%04X", protocolData.head);
                FWLOG_INFO("Count   :%04X", protocolData.count);
                FWLOG_INFO("Len     :%02X", protocolData.len);
                FWLOG_INFO("DevId   :%02X", protocolData.devId);
                FWLOG_INFO("CmdId   :%04X", protocolData.cmdId);
                FWLOG_INFO("CheckSum:%02X", protocolData.checkSum);
                FWLOG_INFO_HEX((char *)protocolData.frame.data(), protocolData.frame.size());
#endif
            } catch(...) {
                FWLOG_ERROR("Upper data parse dump failed!");
                continue;
            }

            /* 数据发送到 WorkManager */
            WorkManager::GetInstance()->SetProtocolData(protocolData, WORK_MANAGER_TYPE_CMD);
        }
    }

    FWLOG_INFO("UpperDataParseThread Exit...");
}



/**
 * @brief 缓冲区中寻找一包完整数据
 * @param [out] frameOut: 完整帧数据
 * @return bool
 * @retval true: 存在完整数据
 * @retval false: 不存在完整数据
 */
bool CommDeviceUpper::FindOnePacketData(std::vector<uint8_t> &frameOut)
{
    bool ret = false;
    char hightBit = 0;
    char lowBit = 0;

    frameOut.clear();
 
    while (1)
    {   
        if (rawDataParseVector_->size() < UPPER_DATA_MIN_LEN) {
            // 缓冲区字节数量小于最小字节，退出等待下一轮
            ret = false;
            break;
        } 

        uint16_t head = (((uint8_t)rawDataParseVector_->at(0)) << 8) | ((uint8_t)rawDataParseVector_->at(1));
        if (head != UPPER_NET_CMD_HEAD_CTL) {
            // 帧头不正确,踢出一个字节
            rawDataParseVector_->erase(rawDataParseVector_->begin());
            continue; 
        }

        uint8_t len = rawDataParseVector_->at(4);

        /**
         * @note: len表示除去帧头的所有字节长度, 因此len + 2表示一帧完整数据应该的长度
         */
        size_t completeFrameLen = len + 2;

        if (rawDataParseVector_->size() < completeFrameLen) {
            // 缓冲区字节数量不满足len要求，退出等待下一轮
            ret = false;
            break;
        }

        // 拆出完整一帧
        frameOut.assign(rawDataParseVector_->begin(), rawDataParseVector_->begin() + completeFrameLen);
        rawDataParseVector_->erase(rawDataParseVector_->begin(), rawDataParseVector_->begin() + completeFrameLen);
        ret = true;
        break;

    }

    return ret;
}
