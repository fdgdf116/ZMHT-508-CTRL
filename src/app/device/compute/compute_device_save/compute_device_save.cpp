/**
 * @file    compute_device_save.cpp
 * @brief   存储板设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#include "compute_device_save.hpp"

#include <thread>
#include <chrono>
#include <sstream>
#include <iomanip>
#include <functional>

#include "config_manager.hpp"

#include "thread.hpp"
#include "x_hardware.h"
#include "net_tools.hpp"
#include "work_manager.hpp"
#include "util.h"

/**
 * @brief 构造函数
 */
ComputeDeviceSave::ComputeDeviceSave() : SaveMongoosePoll_(nullptr),
                                      SaveMongoosePollQuite_(true),
                                      SaveDataParse_(nullptr),
                                      SaveDataParseQuite_(true),
                                      SaveSubmitProc_(nullptr),
                                      SaveSubmitProcQuite_(true),
                                      SaveTemperatureRequest_(nullptr),
                                      SaveTemperatureRequestQuite_(true)
{
    manufacturer = "ZMVision Technology";
    model = "Save Board";
    version = "";
    sn = "";
    status = DEVICE_STATUS_UNKNOW;


    rawDataQueue_ = std::make_unique<BlockQueue<SaveDataType_t>>(SAVE_RAW_DATA_QUEUE_SIZE);
    if (!rawDataQueue_) {
        FWLOG_ERROR("rawDataQueue_ make failed!");
    }

    rawDataParseVector_ = std::make_unique<std::vector<char>>();
    if (!rawDataParseVector_) {
        FWLOG_ERROR("rawDataParseVector_ make failed!");
    }
    rawDataParseVector_->reserve(SAVE_RAW_DATA_PARSE_VECTOR_SIZE);

    dataQueue_ = std::make_unique<BlockQueue<UpperDataProtocolType_t>>(SAVE_PRO_DATA_QUEUE_SIZE);
    if (!dataQueue_) {
        FWLOG_ERROR("dataQueue_ make failed!");
    }
    
    
    cmdSendQueue_ = std::make_unique<BlockQueue<std::vector<uint8_t>>>(SAVE_CMD_DATA_QUEUE_SIZE);
    if (!cmdSendQueue_) {
        FWLOG_ERROR("cmdSendQueue_ make failed!");
    }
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
    NetConfigType_t netConfig;

    do {

        /* 初始化回调函数表 */
        saveMap_ = {
            { SAVE_CMD_RECORD_START,    &ComputeDeviceSave::SaveRecordStart },
            { SAVE_CMD_RECORD_STOP,     &ComputeDeviceSave::SaveRecordStop },
            { SAVE_CMD_DELETE_FILE,     &ComputeDeviceSave::SaveDeleteFile },
            { SAVE_CMD_GET_FILE_LIST,   &ComputeDeviceSave::SaveGetFileList },
            { SAVE_CMD_AI_RECORD_CTRL,  &ComputeDeviceSave::SaveAiRecordCtrl },
            { SAVE_CMD_STATUS_GET,      &ComputeDeviceSave::SaveGetTelemetry }
        };


        /* 读取配置信息 */
        ret = ConfigManager::ReadNetConfig(netConfig);
        if (ret != FW_SUCCESS) {
            FWLOG_ERROR("Cannot read net config info!");
            ret = FW_ERROR;
            break;
        }

        device_.ip = netConfig.save_board.PeerAddr;
        device_.port = netConfig.save_board.PeerCmdPort;
        device_.peerConnect = nullptr;


        /* 创建存储板Mongoose轮询线程 */
        SaveMongoosePoll_ = new std::thread(std::bind(&ComputeDeviceSave::SaveMongoosePollThread, this));
        if (!SaveMongoosePoll_) {
            FWLOG_ERROR("Thread SaveMongoosePollThread create failed!");
            ret = FW_ERROR;
            break;
        } else {
            SaveMongoosePollQuite_ = false;
        }


        /* 创建存储板数据解析线程 */
        SaveDataParse_ = new std::thread(std::bind(&ComputeDeviceSave::SaveDataParseThread, this));
        if (!SaveDataParse_) {
            FWLOG_ERROR("Thread SaveDataParseThread create failed!");
            ret = FW_ERROR;
            break;
        } else {
            SaveDataParseQuite_ = false;
        }

        /* 创建存储板投递数据处理线程 */
        SaveSubmitProc_ = new std::thread(std::bind(&ComputeDeviceSave::SaveSubmitProcThread, this));
        if (!SaveSubmitProc_) {
            FWLOG_ERROR("Thread SaveSubmitProcThread create failed!");
            ret = FW_ERROR;
            break;
        } else {
            SaveSubmitProcQuite_ = false;
        }

        /* 创建存储板温度请求线程 */
        SaveTemperatureRequest_ = new std::thread(std::bind(&ComputeDeviceSave::SaveTemperatureRequestThread, this));
        if (!SaveTemperatureRequest_) {
            FWLOG_ERROR("Thread SaveTemperatureRequestThread create failed!");
            ret = FW_ERROR;
            break;
        } else {
            SaveTemperatureRequestQuite_ = false;
        }



        FWLOG_INFO("Start init compute device Save Resources.");
      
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

    SaveMongoosePollQuite_ = true;
    SaveDataParseQuite_ = true;
    SaveSubmitProcQuite_ = true;
    SaveTemperatureRequestQuite_ = true;
    DestoryThread(SaveMongoosePoll_);
    DestoryThread(SaveDataParse_);
    DestoryThread(SaveSubmitProc_);
    DestoryThread(SaveTemperatureRequest_);

    FWLOG_INFO("Start release compute device Save Resources.");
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


/**
 * @brief 写入协议数据
 * @param [in] data: 协议数据
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceSave::SetProtocolData(UpperDataProtocolType_t &data)
{
    int ret = FW_SUCCESS;

    do {

        if (!dataQueue_) {
            FWLOG_ERROR("The dataQueue_ is nullptr!");
            ret = FW_ERROR;
            break;
        }

        if (dataQueue_->full()) {
            UpperDataProtocolType_t tmpData;
            dataQueue_->wait(tmpData);
            FWLOG_WARN("The dataQueue_ is overflow!");
        }

        dataQueue_->push_back(data);

    } while (0);

    return ret;
}


/**
 * @brief 存储板Mongoose轮询线程
 */
void ComputeDeviceSave::SaveMongoosePollThread(void)
{
    FWLOG_INFO("SaveMongoosePollThread Enter...");

    std::stringstream listenUrl;

    /* 组合URL字符串 */
    listenUrl << "tcp://" << device_.ip << ":" << device_.port;
    FWLOG_INFO("Mongoose create net: \'%s\' ", listenUrl.str().c_str());

    device_.connState = CONN_STATE_DISCONNECTED;
    device_.connect = nullptr;
    device_.peerConnect = nullptr;

    /* Mongoose初始化 */
    mg_mgr_init(&device_.mgr);


    /* 创建 命令 数据 wakeup 管道 */
    device_.wakeupConn_ = mg_mkpipe(&device_.mgr, SaveCmdWakeupHandler, this);
    if (!device_.wakeupConn_) {
        FWLOG_ERROR("Failed to create CMD wakeup pipe");
    } else {
        FWLOG_INFO("CMD wakeup pipe created successfully");
    }

    const int reconnectInterval = 5000; // 重连间隔5s
    uint64_t lastTime = 0;
    uint64_t currentTime = 0;

    while (!SaveMongoosePollQuite_)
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
                    device_.connect = mg_connect(&device_.mgr, listenUrl.str().c_str(), SaveMgHandler, this);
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
        mg_mgr_poll(&device_.mgr, 100);
    }

    /* Mongoose释放 */
    mg_mgr_free(&device_.mgr);


    FWLOG_INFO("SaveMongoosePollThread Exit...");
}

/**
 * @brief 存储板Mongoose事件处理函数
 * @param [in] c: 连接对象句柄
 * @param [in] ev: 事件类型
 * @param [in] ev_data: 事件相关数据
 * @param [in] fn_data: 用户指针
 */
void ComputeDeviceSave::SaveMgHandler(struct mg_connection *c, int ev, void *ev_data, void *fn_data)
{
    ComputeDeviceSave* userPtr = (ComputeDeviceSave*)fn_data;

    if (ev == MG_EV_CONNECT) {

        /* 验证连接对象是否匹配 */
        if (userPtr->device_.connState != CONN_STATE_CONNECTING) {
            FWLOG_WARN("AiMgHandler MG_EV_CONNECT: Unexpected state %d", userPtr->device_.connState);
            return;
        }

        /* 连接到服务端 */
        char remoteAddr[50] = {0};
        mg_straddr(c, remoteAddr, sizeof(remoteAddr));
        FWLOG_INFO("SaveMgHandler new connection connect! Remote(%s)", remoteAddr);

        /* 设置下连接状态 */
        userPtr->device_.connState = CONN_STATE_CONNECTED;

        /* 设置下对端连接句柄，用与发送 */
        userPtr->device_.peerConnect = c;

        /* 链接上存储板后发起一次时间同步 */
        UpperDataProtocolType_t protocolData;
        userPtr->SaveSyncSystemTime(protocolData, fn_data);

    } else if (ev == MG_EV_READ) {
        /* 验证连接对象是否为当前活跃连接 */
        if (c != userPtr->device_.peerConnect) {
            FWLOG_WARN("AiMgHandler MG_EV_READ: Unexpected connection");
            return;
        }

        /* 接收数据 */
        struct mg_str *msg = (struct mg_str *)ev_data;

        // 分包数量
        int packetNum = (msg->len + SAVE_RAW_DATA_BUF_SIZE - 1) / SAVE_RAW_DATA_BUF_SIZE;

        SaveDataType_t data = {0};

        /* 分包入队 */
        for (int i = 0; i < packetNum; i++) {
            // 原始数据偏移位置
            size_t pos = i * SAVE_RAW_DATA_BUF_SIZE;

            if (i == (packetNum - 1)) {
                // 最后一包长度
                size_t lastPacketLen = msg->len - pos;

                memcpy(data.rawData, msg->ptr + pos, lastPacketLen);
                data.len = lastPacketLen;
            } else {

                memcpy(data.rawData, msg->ptr + pos, SAVE_RAW_DATA_BUF_SIZE);
                data.len = SAVE_RAW_DATA_BUF_SIZE;
            }

            if (userPtr->rawDataQueue_) {
                userPtr->rawDataQueue_->push_back(data);
            } else {
                FWLOG_ERROR("SaveMgHandler push back failed, rawDataQueue is nullptr!");
            }
        }

    } else if (ev == MG_EV_CLOSE) {
        /* 验证关闭的连接是否是当前连接 */
        if (c == userPtr->device_.peerConnect) {
            FWLOG_INFO("SaveMgHandler MG_EV_CLOSE: Current connection closed");
            userPtr->device_.connState = CONN_STATE_RECONNECTING;
            userPtr->device_.peerConnect = nullptr;
        } else {
            FWLOG_INFO("SaveMgHandler MG_EV_CLOSE: Old connection closed, ignoring");
        }
    } else if (ev == MG_EV_ERROR) {
        /* 记录错误信息 */
        char* errorMsg = (char*)ev_data;
        FWLOG_ERROR("SaveMgHandler MG_EV_ERROR: %s", errorMsg ? errorMsg : "Unknown error");

        /* 验证出错的连接是否是当前连接 */
        if (c == userPtr->device_.peerConnect) {
            userPtr->device_.connState = CONN_STATE_RECONNECTING;
            userPtr->device_.peerConnect = nullptr;
        }
    }
}


/**
 * @brief 存储板Mongoose 命令数据wakeup事件处理函数
 * @param [in] c: 连接对象句柄
 * @param [in] ev: 事件类型
 * @param [in] ev_data: 事件相关数据
 * @param [in] fn_data: 用户指针
 */
void ComputeDeviceSave::SaveCmdWakeupHandler(struct mg_connection *c, int ev, void *ev_data, void *fn_data)
{
    ComputeDeviceSave* userPtr = (ComputeDeviceSave*)fn_data;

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
            if (userPtr->device_.peerConnect == nullptr) {
                break;
            }

            // 检查缓冲区是否已满
            if (userPtr->device_.peerConnect->send.len >= MAX_SEND_SIZE) {
                break;
            }

            std::vector<uint8_t> dataToSend;
            userPtr->cmdSendQueue_->wait(dataToSend);

            mg_send(userPtr->device_.peerConnect, dataToSend.data(), dataToSend.size());

            count++;
        }
    } else if (ev == MG_EV_CLOSE) {
        // wakeup 管道关闭
        userPtr->device_.wakeupConn_ = nullptr;
    }
}



/**
 * @brief 存储板数据解析线程
 */
void ComputeDeviceSave::SaveDataParseThread(void)
{
    FWLOG_INFO("SaveDataParseThread Enter...");

    SaveDataType_t tmpData = {0};
    UpperDataProtocolType_t protocolData = {0};
    SaveRespondProtocolType_t saveRespond = {0};

    int ret = FW_SUCCESS;

    while (!SaveDataParseQuite_) {

        /* 获取一次原始数据 */
        if (!rawDataQueue_->wait_for(tmpData, 100)) {
            continue;
        } 


        /* 原始数据追加写入缓冲 */
        rawDataParseVector_->insert(rawDataParseVector_->end(), tmpData.rawData, tmpData.rawData + tmpData.len);
#if COMPUTE_DEVICE_SAVE_DEBUG_EN
        FWLOG_DEBUG_HEX(rawDataParseVector_->data(), rawDataParseVector_->size());
#endif

        /* 解析出一包存储板的回复数据 */
        while (FindOnePacketData(saveRespond.fram))
        {

            saveRespond.head = (saveRespond.fram[0] << 24) | (saveRespond.fram[1] << 16) | \
                                (saveRespond.fram[2] << 8) | saveRespond.fram[3];
            saveRespond.len = (saveRespond.fram[4] << 24) | (saveRespond.fram[5] << 16) | \
                                (saveRespond.fram[6] << 8) | saveRespond.fram[7];
            saveRespond.count = (saveRespond.fram[8] << 8) | saveRespond.fram[9];
            saveRespond.cmdId = (saveRespond.fram[10] << 8) | saveRespond.fram[11];
            saveRespond.checkSum = (saveRespond.fram[12] << 24) | (saveRespond.fram[13] << 16) | \
                                (saveRespond.fram[14] << 8) | saveRespond.fram[15]; 

#if COMPUTE_DEVICE_SAVE_DEBUG_EN
            FWLOG_INFO("Head    :%08X", saveRespond.head);
            FWLOG_INFO("Len     :%08X", saveRespond.len);
            FWLOG_INFO("Count   :%04X", saveRespond.count);
            FWLOG_INFO("CmdId   :%04X", saveRespond.cmdId);
            FWLOG_INFO("CheckSum:%08X", saveRespond.checkSum);
            FWLOG_INFO_HEX((char *)saveRespond.fram.data(), saveRespond.fram.size());
#endif
            
            switch ((SaveInternalCMDIdType_e)saveRespond.cmdId) {
                case SAVE_INF_CMD_GET_FILE_LIST: {
                    ret = MakeGetFileListProtocolData(protocolData, saveRespond);
                    break;
                }

                case SAVE_INT_CMD_AI_CTRL_START: {
#if 0   // 这里不再对AI板组包回复，由上位机完成这个动作
                    ret = MakeAiCtrlProtocolData(protocolData, saveRespond);
#else
                    FWLOG_ERROR("Recv %02x cmd respond.", saveRespond.cmdId);
                    ret = FW_ERROR;
#endif
                    break;
                    
                }

                case SAVE_INT_CMD_GET_TELEMETRY: {
                    ret = MakeSaveTelemetryProtocolData(protocolData, saveRespond);
                    break;
                }

                case SAVE_INT_CMD_GET_TEMPERATURE: {
                    ret = MakeSaveTemperatureProtocolData(protocolData, saveRespond);
                    break;
                }

                /* 不对这些回复做处理 */
                case SAVE_INT_CMD_SET_SYSTEM_TIME:
                case SAVE_INT_CMD_WRITE_FPGA_REG:
                case SAVE_INT_CMD_WRITE_PLAN_OP:
                case SAVE_INT_CMD_DELETE_FILE_DIR:
                case SAVE_INT_CMD_AI_CTRL_STOP: {
                    FWLOG_INFO("Recv %02x cmd respond.", saveRespond.cmdId);
                    ret = FW_ERROR;
                    break;   
                }


                default: {
                    FWLOG_INFO("Do not save board respond to the current command:%04X", saveRespond.cmdId);
                    ret = FW_ERROR;
                    break;
                }
            }

            if (ret != FW_SUCCESS) {
                continue;
            }


#if COMPUTE_DEVICE_SAVE_DEBUG_EN
            FWLOG_INFO("Head    :%04X", protocolData.head);
            FWLOG_INFO("Len     :%04X", protocolData.len);
            FWLOG_INFO("Count   :%02X", protocolData.count);
            FWLOG_INFO("CmdId   :%02X", protocolData.cmdId);
            FWLOG_INFO("CheckSum:%04X", protocolData.checkSum);
            FWLOG_INFO_HEX((char *)protocolData.frame.data(), protocolData.frame.size());
#endif
            /* 数据发送到 WorkManager */
            WorkManager::GetInstance()->SetProtocolData(protocolData, WORK_MANAGER_TYPE_CMD);
        }

    }

    FWLOG_INFO("SaveDataParseThread Exit...");
}



/**
 * @brief 缓冲区中寻找一包完整数据
 * @param [out] frameOut: 完整帧数据
 * @return bool
 * @retval true: 存在完整数据
 * @retval false: 不存在完整数据
 */
bool ComputeDeviceSave::FindOnePacketData(std::vector<uint8_t> &frameOut)
{
    bool ret = false;

    frameOut.clear();
 
    while (1)
    {   
        if (rawDataParseVector_->size() < SAVE_DATA_MIN_LEN) {
            // 缓冲区字节数量小于最小字节，退出等待下一轮
            ret = false;
            break;
        } 

        uint32_t head = ((uint8_t)rawDataParseVector_->at(0) << 24) | ((uint8_t)rawDataParseVector_->at(1) << 16) | \
                        ((uint8_t)rawDataParseVector_->at(2) << 8) | (uint8_t)rawDataParseVector_->at(3);
        if (head != SAVE_INTERNAL_CMD_HEAD && head != SAVE_INTERNAL_RECV_HEAD) {
            // 帧头不正确,踢出一个字节
            rawDataParseVector_->erase(rawDataParseVector_->begin());
            continue; 
        }

        uint32_t len = ((uint8_t)rawDataParseVector_->at(4) << 24) | ((uint8_t)rawDataParseVector_->at(5) << 16) | \
                        ((uint8_t)rawDataParseVector_->at(6) << 8) | (uint8_t)rawDataParseVector_->at(7);

        /**
         * @note: len表示应答数据的长度，因此完整帧长度 = 帧头(4) + 帧长(4) + 包计数(2) + 指令ID(2) + 校验(4) + len
         */
        size_t completeFrameLen = 4 + 4 + 2 + 2 + 4 + len;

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


/**
 * @brief 构建获取文件列表命令协议数据
 * @param [out] proData: 构建后的协议数据
 * @param [in] saveRespon: 解析后的存储板回复数据
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceSave::MakeGetFileListProtocolData(UpperDataProtocolType_t &proData, SaveRespondProtocolType_t &saveRespon)
{
    
    int ret = FW_SUCCESS;

    do {

        /**
         * @note 原始数据直接发给上位机
         */
        proData.devId = DEVICE_ID_UPPER;

        proData.frame.clear();
        proData.frame.insert(proData.frame.end(), saveRespon.fram.begin(), saveRespon.fram.begin() + saveRespon.fram.size());

    } while (0);

    return ret;
}


/**
 * @brief 构建AI控制命令协议数据
 * @param [out] proData: 构建后的协议数据
 * @param [in] saveRespon: 解析后的存储板回复数据
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceSave::MakeAiCtrlProtocolData(UpperDataProtocolType_t &proData, SaveRespondProtocolType_t &saveRespon)
{
    int ret = FW_SUCCESS;

    
    unsigned char aiTransBuff[256] = {0};
    int pos = 0;
    uint16_t tmp = 0;

    uint8_t payload = saveRespon.fram.at(16);

    const uint16_t frameHead = UPPER_NET_CMD_HEAD_CTL;
    static uint16_t countNum = 0;

    /**
     * @note AI传输命令数据总长10字节,去除头2个字节,因此len长度应该是8
     */
    const uint8_t cmdLen = 8;
    const uint8_t devId = DEVICE_ID_AI_BOARD;
    const uint16_t cmdId = AI_CMD_IMAGE_TRANS;
    uint8_t crc = 0;
    int crcOffset = 0;
   

    do {

        memset(aiTransBuff, 0x0, sizeof(aiTransBuff));

        tmp = ntohs(frameHead);
        memcpy(aiTransBuff + pos, &tmp, sizeof(uint16_t));
        pos += sizeof(uint16_t);

        /**
         * @note CRC计算范围暂不清楚，暂定 除去帧头所有字节计算
         */
        crcOffset = pos;

        tmp = ntohs(countNum);
        memcpy(aiTransBuff + pos, &tmp, sizeof(uint16_t));
        pos += sizeof(uint16_t);

        memcpy(aiTransBuff + pos, &cmdLen, sizeof(uint8_t));
        pos += sizeof(uint8_t);
        memcpy(aiTransBuff + pos, &devId, sizeof(uint8_t));
        pos += sizeof(uint8_t);

        tmp = ntohs(cmdId);
        memcpy(aiTransBuff + pos, &tmp, sizeof(uint16_t));
        pos += sizeof(uint16_t);

        tmp = (payload == 0x00) ? 0x10 : 0x00;
        memcpy(aiTransBuff + pos, &tmp, sizeof(uint8_t));
        pos += sizeof(uint8_t);

        crc = sum_crc(aiTransBuff + crcOffset, pos - crcOffset);
        memcpy(aiTransBuff + pos, &crc, sizeof(uint8_t));
        pos += sizeof(uint8_t);


        // 填充数据
        proData.head = frameHead;
        proData.count = countNum;
        proData.len = cmdLen;
        proData.devId = devId;
        proData.cmdId = cmdId;
        proData.checkSum = crc;
        proData.frame.clear();
        proData.frame.insert(proData.frame.end(), aiTransBuff, aiTransBuff + pos);

        countNum ++;

    } while (0);

    return ret;
}



/**
 * @brief 构建遥测命令协议数据
 * @param [out] proData: 构建后的协议数据
 * @param [in] saveRespon: 解析后的存储板回复数据
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceSave::MakeSaveTelemetryProtocolData(UpperDataProtocolType_t &proData, SaveRespondProtocolType_t &saveRespon)
{
    int ret = FW_SUCCESS;

    unsigned char saveTelemetryBuff[256] = {0};
    int pos = 0;
    uint16_t tmp = 0;
    int crcOffset = 0;

    uint32_t payloadLen = saveRespon.len;

    const uint16_t frameHead = UPPER_NET_CMD_HEAD_TEL;
    static uint16_t countNum = 0;
    uint8_t cmdLen = 2 + 2 + 2 + payloadLen + 1;
    const uint8_t devId = DEVICE_ID_SAVE_BOARD;
    uint16_t cmdId = SAVE_CMD_STATUS_GET;
    uint8_t crc = 0;
 

    do {

        memset(saveTelemetryBuff, 0x0, sizeof(saveTelemetryBuff));

        tmp = ntohs(frameHead);
        memcpy(saveTelemetryBuff + pos, &tmp, sizeof(uint16_t));
        pos += sizeof(uint16_t);

        /**
         * @note CRC计算范围暂不清楚，暂定 除去帧头所有字节计算
         */
        crcOffset = pos;

        tmp = ntohs(countNum);
        memcpy(saveTelemetryBuff + pos, &tmp, sizeof(uint16_t));
        pos += sizeof(uint16_t);

        memcpy(saveTelemetryBuff + pos, &cmdLen, sizeof(uint8_t));
        pos += sizeof(uint8_t);
        memcpy(saveTelemetryBuff + pos, &devId, sizeof(uint8_t));
        pos += sizeof(uint8_t);

        tmp = ntohs(cmdId);
        memcpy(saveTelemetryBuff + pos, &tmp, sizeof(uint16_t));
        pos += sizeof(uint16_t);

        memcpy(saveTelemetryBuff + pos, saveRespon.fram.data() + 16, payloadLen);
        pos += sizeof(uint8_t) * payloadLen;

        crc = sum_crc(saveTelemetryBuff + crcOffset, pos - crcOffset);
        memcpy(saveTelemetryBuff + pos, &crc, sizeof(uint8_t));
        pos += sizeof(uint8_t);

        // 填充数据
        proData.head = frameHead;
        proData.count = countNum;
        proData.len = cmdLen;
        proData.devId = DEVICE_ID_UPPER; // 这里设备ID给到上位机，用与数据转发
        proData.cmdId = cmdId;
        proData.checkSum = crc;
        proData.frame.clear();
        proData.frame.insert(proData.frame.end(), saveTelemetryBuff, saveTelemetryBuff + pos);

        countNum ++;
    } while (0);

   
    return ret;
}



/**
 * @brief 构建获取温度命令协议数据
 * @param [out] proData: 构建后的协议数据
 * @param [in] saveRespon: 解析后的存储板回复数据
 * @return 参考app_config.h错误码定义
 */
int ComputeDeviceSave::MakeSaveTemperatureProtocolData(UpperDataProtocolType_t &proData, SaveRespondProtocolType_t &saveRespon)
{
    int ret = FW_ERROR;

    uint32_t PLTemp = 0;
    uint32_t PSTemp = 0;

    static uint32_t lastPLTemp = 0;
    static uint32_t lastPSTemp = 0;
    
    // 记录连续超过阈值的次数
    static uint32_t continuousOverTempCount = 0;

    do {

        if (saveRespon.fram.size() < 24) {
            FWLOG_ERROR("Save temperature frame len invalid: %zu", saveRespon.fram.size());
            break;
        }

        try {
            PLTemp = (saveRespon.fram[16] << 24) | (saveRespon.fram[17] << 16) | \
                    (saveRespon.fram[18] << 8) | saveRespon.fram[19];

   
            PSTemp = (saveRespon.fram[20] << 24) | (saveRespon.fram[21] << 16) | \
                    (saveRespon.fram[22] << 8) | saveRespon.fram[23];

        } catch (...) {
            FWLOG_ERROR("The MakeSaveTemperatureProtocolData cmd parse failed!");
            break;
        }



        FWLOG_INFO("Get save board temperature PL(%.2f °C) PS(%.2f °C)", (PLTemp * 0.01), (PSTemp * 0.01));

        // 检查是否超过阈值
        if (PLTemp > SAVE_TEMPERATURE_ABNORMAL_VALUE || PSTemp > SAVE_TEMPERATURE_ABNORMAL_VALUE) {
            continuousOverTempCount++;  // 增加连续超温计数
            
            FWLOG_WARN("Temperature exceeds threshold, count(%d/3) PL(%.2f °C) PS(%.2f °C) Threshold(%.2f °C)", 
                      continuousOverTempCount, (PLTemp * 0.01), (PSTemp * 0.01), (SAVE_TEMPERATURE_ABNORMAL_VALUE * 0.01));
            
            // 连续3次超过阈值才发送报警
            if (continuousOverTempCount >= 3) {
                FWLOG_WARN("Continuous 3 times over temperature, send alarm!");
                
                proData.devId = DEVICE_ID_MASTER_CTRL;
                proData.cmdId = CTRL_CMD_INTERNAL_SAVE_TEMPERATURE_ABNORMAL;
                proData.frame.clear();
                ret = FW_SUCCESS;
                
                // 发送报警后重置计数器，避免重复发送
                continuousOverTempCount = 0;
            }
            break;
        } else {
            // 温度正常，重置计数器
            continuousOverTempCount = 0;
        }

    } while (0);

    lastPLTemp = PLTemp;
    lastPSTemp = PSTemp;

    return ret;
}

/**
 * @brief 存储板投递数据处理线程
 */
void ComputeDeviceSave::SaveSubmitProcThread(void)
{
    bool res = false;
    UpperDataProtocolType_t protocolData = {0};


    while (!SaveSubmitProcQuite_) {   

        /* 等待投递数据 */
        res = dataQueue_->wait_for(protocolData, 200);
        if (!res) {
            continue;
        }

        if (!device_.peerConnect) {
            FWLOG_WARN("No connect Save board, Discard this %d command processing!", protocolData.cmdId);
            WorkManager::GetInstance()->ProcessCMDResponse(protocolData, CMD_RESPONSE_SAVE_BOARD_NOT_CONNECTED);
            continue;
        } 


        /* 根据命令ID执行对应回调函数 */
        auto it = saveMap_.find((SaveCtrlCMDIdType_e)protocolData.cmdId);
        if(it != saveMap_.end()){
            SaveCallback function = it->second;
            if(function != NULL){

#if COMPUTE_DEVICE_SAVE_DEBUG_EN
                FWLOG_INFO("Head    :%04X", protocolData.head);
                FWLOG_INFO("Count   :%04X", protocolData.count);
                FWLOG_INFO("Len     :%02X", protocolData.len);
                FWLOG_INFO("DevId   :%02X", protocolData.devId);
                FWLOG_INFO("CmdId   :%04X", protocolData.cmdId);
                FWLOG_INFO("CheckSum:%02X", protocolData.checkSum);
                FWLOG_INFO_HEX((char *)protocolData.frame.data(), protocolData.frame.size());
#endif

                function(protocolData, this);
            } else {
                FWLOG_ERROR("The %04X cmd callback function is nullptr!", protocolData.cmdId);
                WorkManager::GetInstance()->ProcessCMDResponse(protocolData, CMD_RESPONSE_INVALID_CMD);
                continue;
            }

        } else {
            FWLOG_ERROR("Can't find %04X match callback functin!", protocolData.cmdId);
            WorkManager::GetInstance()->ProcessCMDResponse(protocolData, CMD_RESPONSE_INVALID_CMD);
            continue;
        }
    }

}

/**
 * @brief 存储板温度请求线程
 */
void ComputeDeviceSave::SaveTemperatureRequestThread(void)
{
    FWLOG_INFO("SaveTemperatureRequestThread Enter...");

    uint8_t temperatureData[64] = {0};

    uint32_t head = ntohl(SAVE_INTERNAL_CMD_HEAD);
    uint32_t len = ntohl(0x02);
    uint16_t count = 0;
    uint16_t index = ntohs(SAVE_INT_CMD_GET_TEMPERATURE);
    uint32_t crc = ntohl(0x0);
    uint32_t payload = 0x00;

    while (!SaveTemperatureRequestQuite_) {
        if (!device_.peerConnect) {
            std::this_thread::sleep_for(std::chrono::milliseconds(SAVE_TEMPERATURE_REQ_INTERVAL_MS));
            continue;
        }

        int pos = 0;
        memset(temperatureData, 0x0, sizeof(temperatureData));

        memcpy(temperatureData + pos, &head, sizeof(uint32_t));
        pos += sizeof(uint32_t);
        memcpy(temperatureData + pos, &len, sizeof(uint32_t));
        pos += sizeof(uint32_t);
        memcpy(temperatureData + pos, &count, sizeof(uint16_t));
        pos += sizeof(uint16_t);
        memcpy(temperatureData + pos, &index, sizeof(uint16_t));
        pos += sizeof(uint16_t);
        memcpy(temperatureData + pos, &crc, sizeof(uint32_t));
        pos += sizeof(uint32_t);
        memcpy(temperatureData + pos, &payload, sizeof(uint16_t));
        pos += sizeof(uint16_t);

        std::vector<uint8_t> tmp(temperatureData, temperatureData + pos);
        if (cmdSendQueue_->full()) {
            std::vector<uint8_t> popData;
            cmdSendQueue_->push_back(popData);
            FWLOG_WARN("Cmd data send queue full, drop packet!");
        }
        cmdSendQueue_->push_back(tmp);

        // 唤醒 Mongoose 线程处理队列
        if (device_.wakeupConn_ != nullptr) {
            mg_mgr_wakeup(device_.wakeupConn_);
        }
        
        count++;
        std::this_thread::sleep_for(std::chrono::milliseconds(SAVE_TEMPERATURE_REQ_INTERVAL_MS));
    }

    FWLOG_INFO("SaveTemperatureRequestThread Exit...");
}

/**
 * @brief 开始记录
 * @param [in] data: 协议数据
 */
void ComputeDeviceSave::SaveRecordStart(UpperDataProtocolType_t &data, void *userData)
{
    FWLOG_INFO("The SaveRecordStart callback enter!");

    ComputeDeviceSave *computeSave = (ComputeDeviceSave *)userData;
    int msgLen = sizeof(SaveRequestType_t) + (1024 * sizeof(char));
    char * msg = nullptr;
    int regCnt = 0;

    uint8_t payloadChannelId = 0;
    CMDResponseErrCodeType_e errCode = CMD_RESPONSE_SUCCESS;
    
    int sendNum = 0;

    do {

        try {
            payloadChannelId = data.frame.at(8);
        } catch(...) {
            FWLOG_ERROR("The SaveRecordStart cmd parse failed!");
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }

        msg = (char *)malloc(msgLen);
        if (!msg) {
            FWLOG_ERROR("Malloc %d size failed!", msgLen);
            errCode = CMD_RESPONSE_UNKNOW_ERROR;
            break;
        }

        SaveRequestType_t *request = (SaveRequestType_t *)msg;
        request->cmd_code   = ntohl(SAVE_INTERNAL_CMD_HEAD);
        request->count      = ntohs(0x0001);
        request->index      = ntohs(0x0400);
        request->crc        = ntohl(0x00000000);


        {
            std::vector<SaveXmlRegInfoType_t> xmlInfo;

            regCnt = computeSave->GetRegistersInPath("/system/InitConfig/mod_seq_1/reg_seq", xmlInfo);

            sendNum = 0;

            for (int i = 0; i < regCnt; i++) {

                *(unsigned long *)(msg + sizeof(SaveRequestType_t) + sendNum * (sizeof(unsigned long) + sizeof(int))) = ntohll(xmlInfo[i].addr);
                *(unsigned int *)(msg + sizeof(SaveRequestType_t)+(sendNum)*(sizeof(unsigned long)+sizeof(int))+sizeof(unsigned long)) = ntohl(xmlInfo[i].value);
                sendNum ++;

                FWLOG_INFO("  [%2d] %-25s: 0x%lx = 0x%x", i, xmlInfo[i].name.c_str(), xmlInfo[i].addr, xmlInfo[i].value);
                
                if (xmlInfo[i].delay > 0 || i == regCnt - 1) {
                    request->length = ntohl(sendNum * (sizeof(unsigned long) + sizeof(int)));

                    std::vector<uint8_t> tmp((uint8_t *)msg, (uint8_t *)msg + sizeof(SaveRequestType_t) + sendNum * (sizeof(unsigned long) + sizeof(int)));
                    if (computeSave->cmdSendQueue_->full()) {
                        std::vector<uint8_t> popData;
                        computeSave->cmdSendQueue_->push_back(popData);
                        FWLOG_WARN("Cmd data send queue full, drop packet!");
                    }

                    computeSave->cmdSendQueue_->push_back(tmp);

                    // 唤醒 Mongoose 线程处理队列
                    if (computeSave->device_.wakeupConn_ != nullptr) {
                        mg_mgr_wakeup(computeSave->device_.wakeupConn_);
                    }

                    FWLOG_INFO(" (delay=%dms)", xmlInfo[i].delay);
                    usleep(xmlInfo[i].delay * 1000);
                    sendNum = 0;
                }
            }
            usleep(200 * 1000); 
        }


        for(int ch = 0; ch < 8; ch++) {
            std::vector<SaveXmlRegInfoType_t> xmlInfo;
            std::string path = "/system/InitConfig/mod_seq_0/reg_seq_" + std::to_string(ch);

            sendNum = 0;

            regCnt = computeSave->GetRegistersInPath(path, xmlInfo);

            for (int i = 0; i < regCnt; i++) {

                *(unsigned long *)(msg + sizeof(SaveRequestType_t) + sendNum * (sizeof(unsigned long) + sizeof(int))) = ntohll(xmlInfo[i].addr);
                *(unsigned int *)(msg + sizeof(SaveRequestType_t)+(sendNum)*(sizeof(unsigned long)+sizeof(int))+sizeof(unsigned long)) = ntohl(xmlInfo[i].value);
                sendNum ++;

                FWLOG_INFO("  [%2d] %-25s: 0x%lx = 0x%x", i, xmlInfo[i].name.c_str(), xmlInfo[i].addr, xmlInfo[i].value);
                
                if (xmlInfo[i].delay > 0 || i == regCnt - 1) {
                    request->length = ntohl(sendNum * (sizeof(unsigned long) + sizeof(int)));

                    std::vector<uint8_t> tmp((uint8_t *)msg, (uint8_t *)msg + sizeof(SaveRequestType_t) + sendNum * (sizeof(unsigned long) + sizeof(int)));
                    
                    if (computeSave->cmdSendQueue_->full()) {
                        std::vector<uint8_t> popData;
                        computeSave->cmdSendQueue_->push_back(popData);
                        FWLOG_WARN("Cmd data send queue full, drop packet!");
                    }
                    computeSave->cmdSendQueue_->push_back(tmp);

                    // 唤醒 Mongoose 线程处理队列
                    if (computeSave->device_.wakeupConn_ != nullptr) {
                        mg_mgr_wakeup(computeSave->device_.wakeupConn_);
                    }

                    FWLOG_INFO(" (delay=%dms)", xmlInfo[i].delay);
                    usleep(xmlInfo[i].delay * 1000);
                    sendNum = 0;
                }
            }
            usleep(200 * 1000); 
        }

        request->index      = ntohs(0x0400);

        {
            std::vector<SaveXmlRegInfoType_t> xmlInfo;

            regCnt = computeSave->GetRegistersInPath("/system/StartSystem/mod_seq_1/reg_seq_0", xmlInfo);

            sendNum = 0;

            for (int i = 0; i < regCnt; i++) {

                *(unsigned long *)(msg + sizeof(SaveRequestType_t) + sendNum * (sizeof(unsigned long) + sizeof(int))) = ntohll(xmlInfo[i].addr);
                *(unsigned int *)(msg + sizeof(SaveRequestType_t)+(sendNum)*(sizeof(unsigned long)+sizeof(int))+sizeof(unsigned long)) = ntohl(xmlInfo[i].value);
                sendNum ++;

                FWLOG_INFO("  [%2d] %-25s: 0x%lx = 0x%x", i, xmlInfo[i].name.c_str(), xmlInfo[i].addr, xmlInfo[i].value);
                
                if (xmlInfo[i].delay > 0 || i == regCnt - 1) {
                    request->length = ntohl(sendNum * (sizeof(unsigned long) + sizeof(int)));

                    std::vector<uint8_t> tmp((uint8_t *)msg, (uint8_t *)msg + sizeof(SaveRequestType_t) + sendNum * (sizeof(unsigned long) + sizeof(int)));
                    
                    if (computeSave->cmdSendQueue_->full()) {
                        std::vector<uint8_t> popData;
                        computeSave->cmdSendQueue_->push_back(popData);
                        FWLOG_WARN("Cmd data send queue full, drop packet!");
                    }
                    computeSave->cmdSendQueue_->push_back(tmp);

                    // 唤醒 Mongoose 线程处理队列
                    if (computeSave->device_.wakeupConn_ != nullptr) {
                        mg_mgr_wakeup(computeSave->device_.wakeupConn_);
                    }

                    FWLOG_INFO(" (delay=%dms)", xmlInfo[i].delay);
                    usleep(xmlInfo[i].delay * 1000);
                    sendNum = 0;
                }
            } 

            usleep(200 * 1000); 
        }

        {
            std::vector<SaveXmlRegInfoType_t> xmlInfo;

            regCnt = computeSave->GetRegistersInPath("/system/StartSystem/mod_seq_2/reg_seq_0", xmlInfo);

            sendNum = 0;

            for (int i = 0; i < regCnt; i++) {

                *(unsigned long *)(msg + sizeof(SaveRequestType_t) + sendNum * (sizeof(unsigned long) + sizeof(int))) = ntohll(xmlInfo[i].addr);
                *(unsigned int *)(msg + sizeof(SaveRequestType_t)+(sendNum)*(sizeof(unsigned long)+sizeof(int))+sizeof(unsigned long)) = ntohl(xmlInfo[i].value);
                sendNum ++;

                FWLOG_INFO("  [%2d] %-25s: 0x%lx = 0x%x", i, xmlInfo[i].name.c_str(), xmlInfo[i].addr, xmlInfo[i].value);
                
                if (xmlInfo[i].delay > 0 || i == regCnt - 1) {
                    request->length = ntohl(sendNum * (sizeof(unsigned long) + sizeof(int)));

                    std::vector<uint8_t> tmp((uint8_t *)msg, (uint8_t *)msg + sizeof(SaveRequestType_t) + sendNum * (sizeof(unsigned long) + sizeof(int)));
                    
                    if (computeSave->cmdSendQueue_->full()) {
                        std::vector<uint8_t> popData;
                        computeSave->cmdSendQueue_->push_back(popData);
                        FWLOG_WARN("Cmd data send queue full, drop packet!");
                    }
                    computeSave->cmdSendQueue_->push_back(tmp);

                    // 唤醒 Mongoose 线程处理队列
                    if (computeSave->device_.wakeupConn_ != nullptr) {
                        mg_mgr_wakeup(computeSave->device_.wakeupConn_);
                    }

                    FWLOG_INFO(" (delay=%dms)", xmlInfo[i].delay);
                    usleep(xmlInfo[i].delay * 1000);
                    sendNum = 0;
                }
            } 

            usleep(200 * 1000); 
        }

#if 1
        /* send */
        request->index = ntohs(0x0200);
        request->length = ntohl(0x8 + sizeof(char) * strlen(SAVE_RECORD_FILE_PATH));
    

        // *(unsigned int *)(msg+sizeof(Request)) = 0x00;
        // *(unsigned char *)(msg+sizeof(Request)+sizeof(unsigned int)-1) = (*(unsigned char *)msg_ori+(sizeof(Request_508_proc)));
        
        FWLOG_INFO("Channel id:%02X", payloadChannelId);
        *(unsigned int *)(msg + sizeof(SaveRequestType_t)) = ntohl((int)payloadChannelId);
        *(unsigned int *)(msg + sizeof(SaveRequestType_t) + sizeof(int)) = ntohl(0x1);//开启标志

        memcpy((char *)(msg + sizeof(SaveRequestType_t) + sizeof(int) + sizeof(int)), SAVE_RECORD_FILE_PATH, sizeof(char) * strlen(SAVE_RECORD_FILE_PATH));
        // *(char *)(msg+sizeof(Request)+sizeof(int)+sizeof(int)) = SAVE_RECORD_FILE_PATH;//开启标志
        FWLOG_INFO("memcpy path: %s, len: %ld", SAVE_RECORD_FILE_PATH, sizeof(char) * strlen(SAVE_RECORD_FILE_PATH));

        std::vector<uint8_t> tmp((uint8_t *)msg, (uint8_t *)msg + htonl(request->length) + sizeof(SaveRequestType_t));
        
        if (computeSave->cmdSendQueue_->full()) {
            std::vector<uint8_t> popData;
            computeSave->cmdSendQueue_->push_back(popData);
            FWLOG_WARN("Cmd data send queue full, drop packet!");
        }
        computeSave->cmdSendQueue_->push_back(tmp);

        // 唤醒 Mongoose 线程处理队列
        if (computeSave->device_.wakeupConn_ != nullptr) {
            mg_mgr_wakeup(computeSave->device_.wakeupConn_);
        }

        usleep(200 * 1000); 
#endif

    } while (0);

RET_FREE:

    if (msg) {
        free(msg);
    }

    WorkManager::GetInstance()->ProcessCMDResponse(data, errCode);
}


/**
 * @brief 停止记录
 * @param [in] data: 协议数据
 */
void ComputeDeviceSave::SaveRecordStop(UpperDataProtocolType_t &data, void *userData)
{
    FWLOG_INFO("The SaveRecordStop callback enter!");

    ComputeDeviceSave *computeSave = (ComputeDeviceSave *)userData;
    int msgLen = sizeof(SaveRequestType_t) + (1024 * sizeof(char));
    char * msg = nullptr;
    int regCnt = 0;
    uint8_t payloadChannelId = 0;
    CMDResponseErrCodeType_e errCode = CMD_RESPONSE_SUCCESS;
    int sendNum = 0;

    do {

        try {
            payloadChannelId = data.frame.at(8);
        } catch(...) {
            FWLOG_ERROR("The SaveRecordStop cmd parse failed!");
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }

        msg = (char *)malloc(msgLen);
        if (!msg) {
            FWLOG_ERROR("Malloc %d size failed!", msgLen);
            errCode = CMD_RESPONSE_UNKNOW_ERROR;
            break;
        }

        SaveRequestType_t *request = (SaveRequestType_t *)msg;
        request->cmd_code = ntohl(SAVE_INTERNAL_CMD_HEAD);
        request->count  = ntohs(0x0001);
        request->index  = ntohs(0x0400);
        request->crc    = ntohl(0x00000000);

        // HardwareXml * x_hw = HardwareXml::GetInstance();
        // /* 1.Init Nvme */
        // int set_mps = 7;
        // for(int i=0;i<NCQ_NUM;i++){
        // unsigned long nvme_addr, xdma_ctrl_addr;int nvme_size, xdma_size;ret=0;
        // std::string tmp = "/system/hardware/nvme_controler/index_" + std::to_string(i);
        // ret |= x_hw->GetAttributeByInt64(tmp.data(), "nvme_addr", &nvme_addr);
		// ret |= x_hw->GetAttributeByInt(tmp.data(), "nvme_size", &nvme_size);
		// ret |= x_hw->GetAttributeByInt64(tmp.data(), "xdma_ctrl_addr", &xdma_ctrl_addr);
		// ret |= x_hw->GetAttributeByInt(tmp.data(), "xdma_size", &xdma_size);


        {
            std::vector<SaveXmlRegInfoType_t> xmlInfo;

            regCnt = computeSave->GetRegistersInPath("/system/StopSystem/mod_seq_0/reg_seq_0", xmlInfo);

            sendNum = 0;

            for (int i = 0; i < regCnt; i++) {

                *(unsigned long *)(msg + sizeof(SaveRequestType_t) + sendNum * (sizeof(unsigned long) + sizeof(int))) = ntohll(xmlInfo[i].addr);
                *(unsigned int *)(msg + sizeof(SaveRequestType_t)+(sendNum)*(sizeof(unsigned long)+sizeof(int))+sizeof(unsigned long)) = ntohl(xmlInfo[i].value);
                sendNum ++;

                FWLOG_INFO("  [%2d] %-25s: 0x%lx = 0x%x", i, xmlInfo[i].name.c_str(), xmlInfo[i].addr, xmlInfo[i].value);
                
                if (xmlInfo[i].delay > 0 || i == regCnt - 1) {
                    request->length = ntohl(sendNum * (sizeof(unsigned long) + sizeof(int)));

                    std::vector<uint8_t> tmp((uint8_t *)msg, (uint8_t *)msg + sizeof(SaveRequestType_t) + sendNum * (sizeof(unsigned long) + sizeof(int)));
                    
                    if (computeSave->cmdSendQueue_->full()) {
                        std::vector<uint8_t> popData;
                        computeSave->cmdSendQueue_->push_back(popData);
                        FWLOG_WARN("Cmd data send queue full, drop packet!");
                    }
                    computeSave->cmdSendQueue_->push_back(tmp);

                    // 唤醒 Mongoose 线程处理队列
                    if (computeSave->device_.wakeupConn_ != nullptr) {
                        mg_mgr_wakeup(computeSave->device_.wakeupConn_);
                    }

                    FWLOG_INFO(" (delay=%dms)", xmlInfo[i].delay);
                    usleep(xmlInfo[i].delay * 1000);
                    sendNum = 0;
                }
            } 
        }

#if 1
        /* send */
        request->index = ntohs(0x0200);
        request->length = ntohl(0x00000008);

        // *(unsigned int *)(msg+sizeof(Request)) = 0x00;
        // *(unsigned char *)(msg+sizeof(Request)+sizeof(unsigned int)-1) = (*(unsigned char *)msg_ori+(sizeof(Request_508_proc)));
        FWLOG_INFO("Channel id:%02X", payloadChannelId);
        *(unsigned int *)(msg + sizeof(SaveRequestType_t)) = ntohl((int)payloadChannelId);
        *(unsigned int *)(msg + sizeof(SaveRequestType_t) + sizeof(int)) = ntohl(0x0);//停止标志

        request->length = ntohl(regCnt * (sizeof(unsigned long) + sizeof(int)));     
        
        std::vector<uint8_t> tmp((uint8_t *)msg, (uint8_t *)msg + sizeof(SaveRequestType_t) + htonl(request->length));
        
        if (computeSave->cmdSendQueue_->full()) {
            std::vector<uint8_t> popData;
            computeSave->cmdSendQueue_->push_back(popData);
            FWLOG_WARN("Cmd data send queue full, drop packet!");
        }
        computeSave->cmdSendQueue_->push_back(tmp);

        // 唤醒 Mongoose 线程处理队列
        if (computeSave->device_.wakeupConn_ != nullptr) {
            mg_mgr_wakeup(computeSave->device_.wakeupConn_);
        }

#endif 

    } while (0);

RET_FREE:
    if (msg) {
        free(msg);
    }
    WorkManager::GetInstance()->ProcessCMDResponse(data, errCode);
  

}

/**
 * @brief 删除文件
 * @param [in] data: 协议数据
 */
void ComputeDeviceSave::SaveDeleteFile(UpperDataProtocolType_t &data, void *userData)
{
    FWLOG_INFO("The SaveDeleteFile callback enter!");

    ComputeDeviceSave *computeSave = (ComputeDeviceSave *)userData;
    char * msg = nullptr;
    int regCnt = 0;
    int msgLen = sizeof(SaveRequestType_t) + data.len;

    char payloadDirPath[256] = {0};
    uint32_t payloadType = 0;

    int pos = 0;
    CMDResponseErrCodeType_e errCode = CMD_RESPONSE_SUCCESS;


    do {

        try {
            payloadType = data.frame.at(8);
        } catch(...) {
            FWLOG_ERROR("The SaveDeleteFile cmd parse failed!");
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }

       //换头？
#if 1
        msg = (char *)malloc(msgLen);
        if (!msg) {
            FWLOG_ERROR("Malloc %d size failed!", msgLen);
            errCode = CMD_RESPONSE_UNKNOW_ERROR;
            break;
        }

        SaveRequestType_t *request = (SaveRequestType_t *)msg;
        request->cmd_code = ntohl(SAVE_INTERNAL_CMD_HEAD);
        request->count = ntohs(0x01);
        request->index = ntohs(0x301);
        request->crc = ntohl(0x01);

        /**
         * @note 获取删除文件的绝对路径，路径字符串长度 = len(除去帧头的数据长度) - 7(帧计数2 帧长1 设备id1 指令id2 类型1) - 1(校验1)
         */
        memcpy(payloadDirPath, data.frame.data() + 9, data.len - 8);

        request->length = ntohl(strlen(payloadDirPath) + 4);

        FWLOG_INFO("Delete %s type", (payloadType == 0xAA) ? "file" : ((payloadType == 0xBB) ? "dir" : "unknow"));
        FWLOG_INFO("Delete file dir path:%s", payloadDirPath);

        pos = sizeof(SaveRequestType_t);
        memcpy(msg + pos, &payloadType, sizeof(uint32_t));
        pos += sizeof(uint32_t);

        memcpy(msg + pos, payloadDirPath, strlen(payloadDirPath));
        pos += strlen(payloadDirPath);

        std::vector<uint8_t> tmp((uint8_t *)msg, (uint8_t *)msg + pos);
        
        if (computeSave->cmdSendQueue_->full()) {
            std::vector<uint8_t> popData;
            computeSave->cmdSendQueue_->push_back(popData);
            FWLOG_WARN("Cmd data send queue full, drop packet!");
        }
        computeSave->cmdSendQueue_->push_back(tmp);

        // 唤醒 Mongoose 线程处理队列
        if (computeSave->device_.wakeupConn_ != nullptr) {
            mg_mgr_wakeup(computeSave->device_.wakeupConn_);
        }
#endif 

    } while (0);

RET_FREE:
    if (msg) {
        free(msg);
    }
    WorkManager::GetInstance()->ProcessCMDResponse(data, errCode);


}

/**
 * @brief 获取文件列表
 * @param [in] data: 协议数据
 */
void ComputeDeviceSave::SaveGetFileList(UpperDataProtocolType_t &data, void *userData)
{
    FWLOG_INFO("The SaveGetFileList callback enter!");

    ComputeDeviceSave *computeSave = (ComputeDeviceSave *)userData;
    char * msg = nullptr;
    int regCnt = 0;
    int msgLen = sizeof(SaveRequestType_t) + 4 * sizeof(char);
    CMDResponseErrCodeType_e errCode = CMD_RESPONSE_SUCCESS;

    do {
        msg = (char *)malloc(msgLen);
        if (!msg) {
            FWLOG_ERROR("Malloc %d size failed!", msgLen);
            errCode = CMD_RESPONSE_UNKNOW_ERROR;
            break;
        }

        SaveRequestType_t *request = (SaveRequestType_t *)msg;
        request->cmd_code = ntohl(SAVE_INTERNAL_CMD_HEAD);
        request->length = ntohl(0x4);
        request->count = ntohs(0x01);
        request->index = ntohs(0x303);
        request->crc = ntohl(0x01);

        /* msg_data fulfill */
        *(unsigned int *)(msg + sizeof(SaveRequestType_t)) = 0xaa5590eb;

        std::vector<uint8_t> tmp((uint8_t *)msg, (uint8_t *)msg + msgLen);
        
        if (computeSave->cmdSendQueue_->full()) {
            std::vector<uint8_t> popData;
            computeSave->cmdSendQueue_->push_back(popData);
            FWLOG_WARN("Cmd data send queue full, drop packet!");
        }
        computeSave->cmdSendQueue_->push_back(tmp);

        // 唤醒 Mongoose 线程处理队列
        if (computeSave->device_.wakeupConn_ != nullptr) {
            mg_mgr_wakeup(computeSave->device_.wakeupConn_);
        }
        
    } while (0);

RET_FREE:
    if (msg) {
        free(msg);
    }
    WorkManager::GetInstance()->ProcessCMDResponse(data, errCode);


}

/**
 * @brief AI板记录控制
 * @param [in] data: 协议数据
 */
void ComputeDeviceSave::SaveAiRecordCtrl(UpperDataProtocolType_t &data, void *userData)
{

    FWLOG_INFO("The SaveAiRecordCtrl callback enter!");

    ComputeDeviceSave *computeSave = (ComputeDeviceSave *)userData;
    char * msg = nullptr;
    int regCnt = 0;
    int msgLen = sizeof(SaveRequestType_t) + data.len;
    uint8_t payload = 0;
    CMDResponseErrCodeType_e errCode = CMD_RESPONSE_SUCCESS;

    do {

        try {
            payload = data.frame.at(8);
        } catch(...) {
            FWLOG_ERROR("The SaveAiRecordCtrl cmd parse failed!");
            errCode = CMD_RESPONSE_INVALID_CMD;
            break;
        }

        msg = (char *)malloc(msgLen);
        if (!msg) {
            FWLOG_ERROR("Malloc %d size failed!", msgLen);
            errCode = CMD_RESPONSE_UNKNOW_ERROR;
            break;
        }

        SaveRequestType_t *request = (SaveRequestType_t *)msg;
        request->cmd_code = ntohl(SAVE_INTERNAL_CMD_HEAD);
        request->count = ntohs(0x1);
        request->crc = ntohl(0x0);
        request->length = ntohl(sizeof(char));

        *(unsigned char *)(msg + sizeof(SaveRequestType_t)) = payload;

        // *(unsigned int *)(msg+sizeof(Request)) = 0x00;
        // *(unsigned char *)(msg+sizeof(Request)+sizeof(unsigned int)-1) = (*(unsigned char *)ori_msg+(sizeof(Request_508_proc)));
        FWLOG_INFO("msg_len:%d ori: %02X ", msgLen, payload);

        if(payload == 0x00) {
            request->index = ntohs(0x601);
        } else if(payload == 0x01) {
            request->index = ntohs(0x602);
        }

        std::vector<uint8_t> tmp((uint8_t *)msg, (uint8_t *)msg + htonl(request->length) + sizeof(SaveRequestType_t));
        
        if (computeSave->cmdSendQueue_->full()) {
            std::vector<uint8_t> popData;
            computeSave->cmdSendQueue_->push_back(popData);
            FWLOG_WARN("Cmd data send queue full, drop packet!");
        }
        computeSave->cmdSendQueue_->push_back(tmp);

        // 唤醒 Mongoose 线程处理队列
        if (computeSave->device_.wakeupConn_ != nullptr) {
            mg_mgr_wakeup(computeSave->device_.wakeupConn_);
        }
    } while (0);

RET_FREE:
    if (msg) {
        free(msg);
    }
    WorkManager::GetInstance()->ProcessCMDResponse(data, errCode);

 
}

/**
 * @brief 获取遥测
 * @param [in] data: 协议数据
 */
void ComputeDeviceSave::SaveGetTelemetry(UpperDataProtocolType_t &data, void *userData)
{
    FWLOG_INFO("The SaveGetTelemetry callback enter!");

    ComputeDeviceSave *computeSave = (ComputeDeviceSave *)userData;

    uint8_t telemetryData[128] = {0};

    uint32_t head = ntohl(SAVE_INTERNAL_CMD_HEAD);
    uint32_t len = ntohl(0x02);
    static uint16_t count = 0;
    uint16_t index = ntohs(SAVE_INT_CMD_GET_TELEMETRY);
    uint32_t crc = ntohl(0x0);
    uint16_t payload = 0x00;

    int pos = 0;

    do {

        memset(telemetryData, 0x0, sizeof(telemetryData));

        memcpy(telemetryData + pos, &head, sizeof(uint32_t));
        pos += sizeof(uint32_t);
        memcpy(telemetryData + pos, &len, sizeof(uint32_t));
        pos += sizeof(uint32_t);
        memcpy(telemetryData + pos, &count, sizeof(uint16_t));
        pos += sizeof(uint16_t);
        memcpy(telemetryData + pos, &index, sizeof(uint16_t));
        pos += sizeof(uint16_t);
        memcpy(telemetryData + pos, &crc, sizeof(uint32_t));
        pos += sizeof(uint32_t);
        memcpy(telemetryData + pos, &payload, sizeof(uint16_t));
        pos += sizeof(uint16_t);

        std::vector<uint8_t> tmp(telemetryData, telemetryData + pos);
        
        if (computeSave->cmdSendQueue_->full()) {
            std::vector<uint8_t> popData;
            computeSave->cmdSendQueue_->push_back(popData);
            FWLOG_WARN("Cmd data send queue full, drop packet!");
        }
        computeSave->cmdSendQueue_->push_back(tmp);

        // 唤醒 Mongoose 线程处理队列
        if (computeSave->device_.wakeupConn_ != nullptr) {
            mg_mgr_wakeup(computeSave->device_.wakeupConn_);
        }

        count++;
        
    } while (0);
}



/**
 * @brief 同步系统时间
 * @param [in] data: 协议数据
 */
void ComputeDeviceSave::SaveSyncSystemTime(UpperDataProtocolType_t &data, void *userData)
{
    FWLOG_INFO("The SaveSyncSystemTime callback enter!");

    ComputeDeviceSave *computeSave = (ComputeDeviceSave *)userData;
    char * msg = nullptr;
    int regCnt = 0;
    uint64_t payload = time(NULL);
    int msgLen = sizeof(SaveRequestType_t) + sizeof(payload);

    do {
        msg = (char *)malloc(msgLen);
        if (!msg) {
            FWLOG_ERROR("Malloc %d size failed!", msgLen);
            break;
        }

        SaveRequestType_t *request = (SaveRequestType_t *)msg;
        request->cmd_code = ntohl(SAVE_INTERNAL_CMD_HEAD);
        request->count = ntohs(0x1);
        request->crc = ntohl(0x0);
        request->length = ntohl(sizeof(payload));
        request->index = ntohs(SAVE_INT_CMD_SET_SYSTEM_TIME);

        *(uint64_t *)(msg + sizeof(SaveRequestType_t)) = payload;

        FWLOG_INFO("msg_len:%d ori: %ld ", msgLen, payload);

        std::vector<uint8_t> tmp((uint8_t *)msg, (uint8_t *)msg + htonl(request->length) + sizeof(SaveRequestType_t));
        
        if (computeSave->cmdSendQueue_->full()) {
            std::vector<uint8_t> popData;
            computeSave->cmdSendQueue_->push_back(popData);
            FWLOG_WARN("Cmd data send queue full, drop packet!");
        }
        computeSave->cmdSendQueue_->push_back(tmp);

        // 唤醒 Mongoose 线程处理队列
        if (computeSave->device_.wakeupConn_ != nullptr) {
            mg_mgr_wakeup(computeSave->device_.wakeupConn_);
        }
    } while (0);

RET_FREE:
    if (msg) {
        free(msg);
    }
}

/**
 * @brief 获取XML路径下所有寄存器
 * @note 参考陈佳豪输出存储板代码
 * @param [in] base_path: XML路径字符串
 * @param [out] info: 存储获取到的寄存器信息
 * @return int > 0 成功， < 0 失败
 */
int ComputeDeviceSave::GetRegistersInPath(const std::string& base_path, std::vector<SaveXmlRegInfoType_t> &info)
{
    std::string xmlPath = FIRMEWARE_APP_HOME_PATH + std::string("/") + SAVE_BOARD_XML_PATH; 
    HardwareXml x_hw(xmlPath.c_str());

    FWLOG_INFO("Get xml path: %s", base_path.c_str());

    int sent_count = 0;
    int ret = 0, num = 100;
    ret |= x_hw.GetAttributeByInt(base_path.data(), "num", &num);

    FWLOG_INFO("Get num: %d", num);
    if (ret != 0) {
        FWLOG_ERROR("base_path: %s not find", base_path.c_str());
        return -1;
    }

    num = num > 100 ? 100 : num;
    for (int reg_idx = 1; reg_idx <= num; reg_idx++) {  // 假设最多100个寄存器
        std::string path = base_path + "/reg_" + std::to_string(reg_idx);
        
        unsigned long addr = 0;
        int val = 0;
        int delay = 0;
        std::string name;
        
        ret = 0;
        ret |= x_hw.GetAttributeByString(path.data(), "name", &name);
        ret |= x_hw.GetAttributeByInt(path.data(), "delay", &delay);

        ret |= x_hw.GetAttributeByInt64(path.data(), "addr", &addr);
        ret |= x_hw.GetAttributeByInt(path.data(), "val", &val);

        if (ret != 0) {
            // 这个索引不存在，停止遍历
            if (reg_idx > 1) break;  // 至少找到了1个寄存器
            // log("reg %d not find\r\n", reg_idx);
            continue;
        }

        SaveXmlRegInfoType_t tmpInfo;
        tmpInfo.name = name;
        tmpInfo.addr = addr;
        tmpInfo.value = val;
        tmpInfo.delay = delay;
        info.push_back(tmpInfo);
        
        // FWLOG_INFO("  [%2d] %-25s: 0x%lx = 0x%x", reg_idx, name.c_str(), addr, val);
        // if (delay > 0) {
        //     FWLOG_INFO(" (delay=%dms)", delay);
            // usleep(delay * 1000);
        // }
        
        sent_count++;
    }
    
    // 如果数字索引没找到，尝试获取子节点列表
    if (sent_count == 0) {
        std::list<std::string> reg_nodes;
        if (x_hw.GetChildList((char*)base_path.c_str(), &reg_nodes) == 0) {
            for (const auto& node : reg_nodes) {
                std::string path = base_path + "/" + node;
                
                unsigned long addr = 0;
                int val = 0;
                int delay = 0;
                std::string name;
                
                int ret = 0;
                ret |= x_hw.GetAttributeByString(path.data(), "name", &name);
                ret |= x_hw.GetAttributeByInt(path.data(), "delay", &delay);

                ret |= x_hw.GetAttributeByInt64(path.data(), "addr", &addr);
                ret |= x_hw.GetAttributeByInt(path.data(), "val", &val);
                
                if (ret == 0) {
                    // write_register(addr, val);
                    // FWLOG_INFO("  %-25s: 0x%lx = 0x%x", name.c_str(), addr, val);
                    // if (delay > 0) {
                    //     FWLOG_INFO(" (delay=%dms)", delay);
                        // usleep(delay * 1000);
                    // }
                    
                    sent_count++;
                }
                
                SaveXmlRegInfoType_t tmpInfo;
                tmpInfo.name = name;
                tmpInfo.addr = addr;
                tmpInfo.value = val;
                tmpInfo.delay = delay;
                info.push_back(tmpInfo);
 
            }
        }
    }
    
    FWLOG_INFO("Send Total %d regusters", sent_count);
    return sent_count;
}


