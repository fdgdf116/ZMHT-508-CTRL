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

#include "work_manager.hpp"

#include "thread.hpp"
#include "config_manager.hpp"

/**
 * @brief 构造函数
 */
ComputeDeviceAI::ComputeDeviceAI() : AiMongoosePoll_(nullptr),
                                    AiMongoosePollQuite_(true),
                                    AiDataParse_(nullptr),
                                    AiDataParseQuite_(true)
{
    manufacturer = "ZMVision Technology";
    model = "AI Board";
    version = "";
    sn = "";
    status = DEVICE_STATUS_UNKNOW;
    type = DEVICE_COMPUTE;

    
    rawDataQueue_ = std::make_unique<BlockQueue<AiDataType_t>>(AI_RAW_DATA_QUEUE_SIZE);
    if (!rawDataQueue_) {
        FWLOG_ERROR("rawDataQueue_ make failed!");
    }

    rawDataParseVector_ = std::make_unique<std::vector<char>>();
    if (!rawDataParseVector_) {
        FWLOG_ERROR("rawDataParseVector_ make failed!");
    }
    rawDataParseVector_->reserve(AI_RAW_DATA_PARSE_VECTOR_SIZE);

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
    NetConfigType_t netConfig;

    do {

        /* 读取配置信息 */
        ret = ConfigManager::ReadNetConfig(netConfig);
        if (ret != FW_SUCCESS) {
            FWLOG_ERROR("Cannot read net config info!");
            ret = FW_ERROR;
            break;
        }

        device_.ip = netConfig.ai_board.PeerAddr;
        device_.port = netConfig.ai_board.PeerCmdPort;
        device_.peerConnect = nullptr;

        /* 创建AI板Mongoose轮询线程 */
        AiMongoosePoll_ = new std::thread(std::bind(&ComputeDeviceAI::AiMongoosePollThread, this));
        if (!AiMongoosePoll_) {
            FWLOG_ERROR("Thread AiMongoosePollThread create failed!");
            ret = FW_ERROR;
            break;
        } else {
            AiMongoosePollQuite_ = false;
        }

        /* 创建AI板数据解析线程 */
        AiDataParse_ = new std::thread(std::bind(&ComputeDeviceAI::AiDataParseThread, this));
        if (!AiDataParse_) {
            FWLOG_ERROR("Thread AiDataParseThread create failed!");
            ret = FW_ERROR;
            break;
        } else {
            AiDataParseQuite_ = false;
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
    AiDataParseQuite_ = true;
    DestoryThread(AiMongoosePoll_);
    DestoryThread(AiDataParse_);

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
    CMDResponseErrCodeType_e errCode = CMD_RESPONSE_SUCCESS;

    do {
        switch (data.cmdId) {
            case AiDeviceCMDIdType_e::AI_CMD_FPGA: {
                FWLOG_WARN("This %04X command id is not supported!", data.cmdId);
                errCode = CMD_RESPONSE_INVALID_CMD;

                break;
            }

            case AiDeviceCMDIdType_e::AI_CMD_AI: {
                FWLOG_WARN("This %04X command id is not supported!", data.cmdId);
                errCode = CMD_RESPONSE_INVALID_CMD;

                break;
            }

            case AiDeviceCMDIdType_e::AI_CMD_START_DETECT:
            case AiDeviceCMDIdType_e::AI_CMD_IMAGE_TRANS:
            case AiDeviceCMDIdType_e::AI_CMD_STATUS_GET: {

                if (!device_.peerConnect) {
                    FWLOG_WARN("No connect Ai board, cannot mg_send msg!");
                    ret = FW_ERROR;
                    errCode = CMD_RESPONSE_AI_BOARD_NOT_CONNECTED;
                    break;
                }

                FWLOG_INFO("Get ai board cmd %x, trans to ai board.", data.cmdId);

                /* 原始数据透传 */
                if (!mg_send(device_.peerConnect, data.frame.data(), data.frame.size())) {
                    FWLOG_ERROR("Ai device mg_send failed!");
                    errCode = CMD_RESPONSE_UNKNOW_ERROR;
                    ret = FW_ERROR;
                } else {
                    ret = FW_SUCCESS;
                }
                break;
            }

            default: {
                FWLOG_ERROR("Invalid cmd Id:%d", data.cmdId);
                ret = FW_ERROR;
                errCode = CMD_RESPONSE_INVALID_CMD;
                break;
            }

        }
    } while (0);

    WorkManager::GetInstance()->ProcessCMDResponse(data, errCode);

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
    device_.connect = nullptr;
    device_.peerConnect = nullptr;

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

                    /* 关闭旧连接（如果存在） */
                    if (device_.connect != nullptr && device_.connect->is_closing == 0) {
                        device_.connect->is_closing = 1;
                        device_.connect = nullptr;
                    }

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

                    /* 超时时标记连接关闭 */
                    if (device_.connect != nullptr && device_.connect->is_closing == 0) {
                        device_.connect->is_closing = 1;
                        device_.connect = nullptr;
                    }

                    device_.connState = CONN_STATE_RECONNECTING;
                    lastTime = currentTime;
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
                    device_.peerConnect = nullptr;
                    lastTime = currentTime;
                }
                break;
            }
        }
        
        /* Mongoose轮询，每100ms轮询一次 */
        mg_mgr_poll(&device_.mgr, 10);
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

        /* 验证连接对象是否匹配 */
        if (userPtr->device_.connState != CONN_STATE_CONNECTING) {
            FWLOG_WARN("AiMgHandler MG_EV_CONNECT: Unexpected state %d", userPtr->device_.connState);
            return;
        }

        /* 连接到服务端 */
        char remoteAddr[50] = {0};
        mg_straddr(c, remoteAddr, sizeof(remoteAddr));
        FWLOG_INFO("AiMgHandler new connection connect! Remote(%s)", remoteAddr);

        /* 设置下连接状态 */
        userPtr->device_.connState = CONN_STATE_CONNECTED;

        /* 设置下对端连接句柄，用与发送 */
        userPtr->device_.peerConnect = c;

    } else if (ev == MG_EV_READ) {
        /* 验证连接对象是否为当前活跃连接 */
        if (c != userPtr->device_.peerConnect) {
            FWLOG_WARN("AiMgHandler MG_EV_READ: Unexpected connection");
            return;
        }

        /* 接收数据 */
        struct mg_str *msg = (struct mg_str *)ev_data;

        // 分包数量
        int packetNum = (msg->len + AI_RAW_DATA_BUF_SIZE - 1) / AI_RAW_DATA_BUF_SIZE;

        AiDataType_t data = {0};

        /* 分包入队 */
        for (int i = 0; i < packetNum; i++) {
            // 原始数据偏移位置
            size_t pos = i * AI_RAW_DATA_BUF_SIZE;

            if (i == (packetNum - 1)) {
                // 最后一包长度
                size_t lastPacketLen = msg->len - pos;

                memcpy(data.rawData, msg->ptr + pos, lastPacketLen);
                data.len = lastPacketLen;
            } else {

                memcpy(data.rawData, msg->ptr + pos, AI_RAW_DATA_BUF_SIZE);
                data.len = AI_RAW_DATA_BUF_SIZE;
            }

            if (userPtr->rawDataQueue_) {
                if (userPtr->rawDataQueue_->full()){
                    AiDataType_t tempData = {};
                    userPtr->rawDataQueue_->wait(tempData);
                    FWLOG_WARN("AiMgHandler rawDataQueue overflow!");
                }
                userPtr->rawDataQueue_->push_back(data);
            } else {
                FWLOG_ERROR("AiMgHandler push back failed, rawDataQueue is nullptr!");
            }
        }

        mg_iobuf_del(&c->recv, 0, msg->len);
    } else if (ev == MG_EV_CLOSE) {
        /* 验证关闭的连接是否是当前连接 */
        if (c == userPtr->device_.peerConnect) {
            FWLOG_INFO("AiMgHandler MG_EV_CLOSE: Current connection closed");
            userPtr->device_.connState = CONN_STATE_RECONNECTING;
            userPtr->device_.peerConnect = nullptr;
        } else {
            FWLOG_INFO("AiMgHandler MG_EV_CLOSE: Old connection closed, ignoring");
        }
    } else if (ev == MG_EV_ERROR) {
        /* 记录错误信息 */
        char* errorMsg = (char*)ev_data;
        FWLOG_ERROR("AiMgHandler MG_EV_ERROR: %s", errorMsg ? errorMsg : "Unknown error");

        /* 验证出错的连接是否是当前连接 */
        if (c == userPtr->device_.peerConnect) {
            userPtr->device_.connState = CONN_STATE_RECONNECTING;
            userPtr->device_.peerConnect = nullptr;
        }
    }
}


/**
 * @brief AI板数据解析线程
 */
void ComputeDeviceAI::AiDataParseThread(void)
{
    FWLOG_INFO("AiDataParseThread Enter...");

    AiDataType_t tmpData = {0};
    bool ret = false;
    int mode = -1;
    UpperDataProtocolType_t protocolData = {0};


    while (!AiDataParseQuite_)
    {
        /* 获取一次原始数据 */
        if (!rawDataQueue_->wait_for(tmpData, 100)) {
            continue;
        }

        /* 原始数据追加写入缓冲 */
        rawDataParseVector_->insert(rawDataParseVector_->end(), tmpData.rawData, tmpData.rawData + tmpData.len);
#if COMPUTE_DEVICE_AI_DEBUG_EN
        FWLOG_DEBUG_HEX(rawDataParseVector_->data(), rawDataParseVector_->size());
#endif

        while (FindOnePacketData(protocolData.frame, &mode))
        {
            if(mode == 0){
                protocolData.head = (protocolData.frame[0] << 8) | protocolData.frame[1];
                protocolData.count = (protocolData.frame[2] << 8) | protocolData.frame[3];
                protocolData.len = protocolData.frame[4];
                protocolData.devId = protocolData.frame[5];
                protocolData.cmdId = (protocolData.frame[6] << 8) | protocolData.frame[7];
                protocolData.checkSum = protocolData.frame.back();
            }else if(mode == 1){
                protocolData.head_ = (protocolData.frame[0] << 24) | (protocolData.frame[1] << 16) | \
                (protocolData.frame[2] << 8) | protocolData.frame[3];
                protocolData.len = (protocolData.frame[4] << 24) | (protocolData.frame[5] << 16) | \
                (protocolData.frame[6] << 8) | protocolData.frame[7];
                protocolData.count = (protocolData.frame[2] << 8) | protocolData.frame[3];
            }
            

            /**
             * @note AI板给的遥测设备ID为主控板，这里将其修改为上位机，用于WorkManagerRecvThread正确转发
             */
            if (protocolData.head == UPPER_NET_CMD_HEAD_TEL) {
                protocolData.devId = DEVICE_ID_UPPER;
                /* 数据发送到 WorkManager */
                WorkManager::GetInstance()->SetProtocolData(protocolData, WORK_MANAGER_TYPE_CMD);
                FWLOG_INFO("Get once ai board telemetry.");
            } else if (protocolData.head_ == UPPER_NET_CMD_HEAD_IMAGE) {
                protocolData.devId = DEVICE_ID_UPPER_AI_DATA;
                /* 数据发送到 WorkManager */
                WorkManager::GetInstance()->SetProtocolData(protocolData, WORK_MANAGER_TYPE_DATA);
            }


#if COMPUTE_DEVICE_AI_DEBUG_EN
            FWLOG_INFO("Head    :%04X", protocolData.head);
            FWLOG_INFO("Count   :%04X", protocolData.count);
            FWLOG_INFO("Len     :%02X", protocolData.len);
            FWLOG_INFO("DevId   :%02X", protocolData.devId);
            FWLOG_INFO("CmdId   :%04X", protocolData.cmdId);
            FWLOG_INFO("CheckSum:%02X", protocolData.checkSum);
            FWLOG_INFO_HEX((char *)protocolData.frame.data(), protocolData.frame.size());
#endif

            /**
             * @note: 这里处理完一轮后重置下这两个头，不然下一轮会一直是上一次的头，导致数据丢失
             */
            protocolData.head = 0;
            protocolData.head_ = 0;

        }
    }

    FWLOG_INFO("AiDataParseThread Enter...");
}


/**
 * @brief 缓冲区中寻找一包完整数据
 * @param [out] frameOut: 完整帧数据
 * @return bool
 * @retval true: 存在完整数据
 * @retval false: 不存在完整数据
 */
bool ComputeDeviceAI::FindOnePacketData(std::vector<uint8_t> &frameOut,int *mode_)
{
    bool ret = false;
    char hightBit = 0;
    char lowBit = 0;
    //int mode = -1;
    uint32_t len = 0;
    frameOut.clear();
 
    while (1)
    {   
        if (rawDataParseVector_->size() < UPPER_DATA_MIN_LEN) {
            // 缓冲区字节数量小于最小字节，退出等待下一轮
            ret = false;
            break;
        }

        uint16_t head = (((uint8_t)rawDataParseVector_->at(0)) << 8) | ((uint8_t)rawDataParseVector_->at(1));
        uint32_t head1 = (((uint8_t)rawDataParseVector_->at(0)) << 24) | (((uint8_t)rawDataParseVector_->at(1)) << 16) | \
            (((uint8_t)rawDataParseVector_->at(2)) << 8) | (((uint8_t)rawDataParseVector_->at(3)));

        if (head == UPPER_NET_CMD_HEAD_CTL || head == UPPER_NET_CMD_HEAD_TEL) {
            // 帧头不正确,踢出一个字节
            *mode_ = 0;
        }else if(head1 == UPPER_NET_CMD_HEAD_IMAGE){
            *mode_ = 1;
        }else{
            *mode_ = -1;
            rawDataParseVector_->erase(rawDataParseVector_->begin());
            continue;
        }
    
        if(*mode_ == 0){
            len = rawDataParseVector_->at(4);

            if (rawDataParseVector_->size() < (len + 2)) {
                // 缓冲区字节数量不满足len要求，退出等待下一轮
                ret = false;
                break;
            }
            // 拆出完整一帧
            frameOut.assign(rawDataParseVector_->begin(), rawDataParseVector_->begin() + len + 2);
            rawDataParseVector_->erase(rawDataParseVector_->begin(), rawDataParseVector_->begin() + len + 2);
        }else if(*mode_ == 1){
            len = ((uint8_t)rawDataParseVector_->at(4) << 24) | ((uint8_t)rawDataParseVector_->at(5) << 16) | ((uint8_t)rawDataParseVector_->at(6) << 8) | (uint8_t)rawDataParseVector_->at(7);

            if (rawDataParseVector_->size() < (len + 16)){
                // 缓冲区字节数量不满足len要求，退出等待下一轮
                ret = false;
                break;
            }
            // 拆出完整一帧
            frameOut.assign(rawDataParseVector_->begin(), rawDataParseVector_->begin() + len + 16);
            rawDataParseVector_->erase(rawDataParseVector_->begin(), rawDataParseVector_->begin() + len + 16);
        }
        
        ret = true;
        break;

    }

    return ret;
}