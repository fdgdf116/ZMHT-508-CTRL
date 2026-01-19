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
                                    UpperDataParseQuite_(true)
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
    DestoryThread(UpperMongoosePoll_);
    DestoryThread(UpperDataParse_);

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
    FWLOG_WARN("No support Ctrl");
    return 0;
}

/**
 * @brief 写入协议数据
 * @param [in] data: 协议数据
 * @return 参考app_config.h错误码定义
 */
int CommDeviceUpper::SetProtocolData(UpperDataProtocolType_t &data)
{
    int ret = FW_SUCCESS;

    do {

        if (!device_.cmdConfig.peerConnect) {
            FWLOG_ERROR("No connect Upper, cannot mg_send msg!");
            ret = FW_ERROR;
            break;
        }

        /* 原始数据透传 */
        if (!mg_send(device_.cmdConfig.peerConnect, data.frame.data(), data.frame.size())) {
            FWLOG_ERROR("Upper device mg_send failed!");
            ret = FW_ERROR;
        } else {
            ret = FW_SUCCESS;
        }
        break;

    } while (0);

    return ret;
}

/**
 * @brief 写入协议DMA数据
 * @param [in] data: 协议数据
 * @return 参考app_config.h错误码定义
 */
int CommDeviceUpper::SetProtocolDataDma(UpperDataProtocolType_t &data)
{
    // 1. 基础检查
    if (!device_.interfaceDataConfig.peerConnect) {
        // 如果还没有客户端连接，直接丢弃数据，防止队列爆满OOM
        // FWLOG_WARN("No client connected, drop DMA data.");
        return FW_ERROR;
    }

    if (data.dmaDataAddr == nullptr || data.dmaDataLen == 0) {
        return FW_ERROR;
    }

    // 2. 准备数据容器并进行深拷贝
    // 必须拷贝！因为 WorkManager 传过来的是指针，指向的内存可能会被底层 DMA 线程复用。
    std::vector<char> buffer(data.dmaDataLen);
    memcpy(buffer.data(), data.dmaDataAddr, data.dmaDataLen);

    // // 3. 加锁入队
    {
        std::lock_guard<std::mutex> lock(dmaMutex_);
        
        if (dmaSendQueue_.size() > 1024) {
            FWLOG_WARN("DMA send queue full, drop packet!");
            // 丢弃最旧的或者直接不入队，这里选择丢弃最旧的
            dmaSendQueue_.pop();
        }
        
        dmaSendQueue_.push(std::move(buffer));
    }

    // 4. (可选) 如果你希望 Mongoose 线程尽快响应，可以调用 wakeup
    // mg_mgr_wakeup(device_.interfaceDataConfig.peerConnect);

    return FW_SUCCESS;
}

/**
 * @brief 写入协议AI切片数据
 * @param [in] data: 协议数据
 * @return 参考app_config.h错误码定义
 */
int CommDeviceUpper::SetProtocolDataAiSlice(UpperDataProtocolType_t &data)
{
    int ret = FW_SUCCESS;

    do {

        if (!device_.aiDataConfig.peerConnect) {
            FWLOG_ERROR("No connect Upper, cannot mg_send msg!");
            ret = FW_ERROR;
            break;
        }

        /* 原始数据透传 */
        if (!mg_send(device_.aiDataConfig.peerConnect, data.frame.data(), data.frame.size())) {
            FWLOG_ERROR("Upper device mg_send failed!");
            ret = FW_ERROR;
        } else {
            ret = FW_SUCCESS;
        }
        break;

    } while (0);

    return ret;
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
    } else if (ev == MG_EV_ERROR) {
        /* 错误事件 */
        FWLOG_ERROR("UpperMgHandler event error:%s", (char *)ev_data);
        userPtr->device_.aiDataConfig.peerConnect = nullptr;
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
    } else if (ev == MG_EV_ERROR) {
        /* 错误事件 */
        FWLOG_INFO("UpperMgHandler close connect");
    
        // 1. 停止入队标志
        userPtr->device_.interfaceDataConfig.peerConnect = nullptr;

        // 2. 【新增】强制清空发送队列，释放所有积压内存
        {
            std::lock_guard<std::mutex> lock(userPtr->dmaMutex_);
            
            // 使用 swap 技巧快速清空队列并释放内存
            std::queue<std::vector<char>> empty;
            std::swap(userPtr->dmaSendQueue_, empty);
            
            FWLOG_INFO("Connection closed. Cleared DMA queue memory.");
        }
    } else if (ev == MG_EV_POLL) {
        // 每次轮询时，尝试发送队列里的数据
        // 我们可以限制每次发送的包数，或者全部发完
        while (true) {
            std::vector<char> dataToSend;
            
            // 1. 加锁取数据
            {
                std::lock_guard<std::mutex> lock(userPtr->dmaMutex_);
                if (userPtr->dmaSendQueue_.empty()) {
                    break; // 没数据了，退出循环
                }
                
                // Mongoose 内部有发送缓冲区大小限制，如果堆积太多还没发出去，就先别往里塞了
                // c->send.len 是当前 Mongoose 缓存的待发送数据量
                if (c->send.len > 100 * 1024 * 1024) { 
                    // 比如积压了 10MB 还没发，就先等等，下一轮 poll 再来
                    break; 
                }

                dataToSend = std::move(userPtr->dmaSendQueue_.front());
                userPtr->dmaSendQueue_.pop();
            }

            // 2. 调用 mg_send (此时在 Mongoose 线程内，绝对安全)
            // FWLOG_INFO("Sending DMA data size: %lu", dataToSend.size());
            mg_send(c, dataToSend.data(), dataToSend.size());
        }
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

            /* 数据发送到 WorkManager */
            WorkManager::GetInstance()->SetProtocolData(protocolData);
        }
    }

    FWLOG_INFO("UpperDataParseThread Enter...");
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