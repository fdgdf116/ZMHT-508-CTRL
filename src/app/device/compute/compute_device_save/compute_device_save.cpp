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

#include "thread.hpp"

/**
 * @brief 构造函数
 */
ComputeDeviceSave::ComputeDeviceSave() : SaveMongoosePoll_(nullptr),
                                      SaveMongoosePollQuite_(true),
                                      SaveDataParse_(nullptr),
                                      SaveDataParseQuite_(true),
                                      SaveSubmitProc_(nullptr),
                                      SaveSubmitProcQuite_(true)  
{
    manufacturer = "ZMVision Technology";
    model = "Save Board";
    version = "";
    sn = "";
    status = DEVICE_STATUS_UNKNOW;

    // TODO: 暂时写死，后面使用配置文件方式或宏定义
    device_.ip = "0.0.0.0";
    device_.port = "8080";

    rawDataQueue_ = std::make_unique<BlockQueue<SaveDataType_t>>(SAVE_RAW_DATA_QUEUE_SIZE);
    if (!rawDataQueue_) {
        FWLOG_ERROR("rawDataQueue_ make failed!");
    }

    dataQueue_ = std::make_unique<BlockQueue<UpperDataProtocolType_t>>(SAVE_PRO_DATA_QUEUE_SIZE);
    if (!dataQueue_) {
        FWLOG_ERROR("dataQueue_ make failed!");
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

    do {

        /* 初始化回调函数表 */
        saveMap_ = {
            { SAVE_CMD_RECORD_START,    &ComputeDeviceSave::SaveRecordStart },
            { SAVE_CMD_RECORD_STOP,     &ComputeDeviceSave::SaveRecordStop },
            { SAVE_CMD_DELETE_FILE,     &ComputeDeviceSave::SaveDeleteFile },
            { SAVE_CMD_GET_FILE_LIST,   &ComputeDeviceSave::SaveGetFileList },
            { SAVE_CMD_AI_RECORD_CTRL,  &ComputeDeviceSave::SaveAiRecordCtrl },
        };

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
    DestoryThread(SaveMongoosePoll_);
    DestoryThread(SaveDataParse_);
    DestoryThread(SaveSubmitProc_);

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

    /* Mongoose初始化 */
    mg_mgr_init(&device_.mgr);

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

        /* 连接到服务端 */
        char remoteAddr[50] = {0};
        mg_straddr(c, remoteAddr, sizeof(remoteAddr));
        FWLOG_INFO("SaveMgHandler new connection connect! Remote(%s)", remoteAddr);

        /* 设置下连接状态 */
        userPtr->device_.connState = CONN_STATE_CONNECTED;

        /* 设置下对端连接句柄，用与发送 */
        userPtr->device_.peerConnect = c;

    } else if (ev == MG_EV_READ) {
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
        userPtr->device_.connState = CONN_STATE_RECONNECTING;
    } else if (ev == MG_EV_ERROR) {
        userPtr->device_.connState = CONN_STATE_RECONNECTING;
    }
}



/**
 * @brief 存储板数据解析线程
 */
void ComputeDeviceSave::SaveDataParseThread(void)
{
    FWLOG_INFO("SaveDataParseThread Enter...");

    SaveDataType_t tmpData = {0};

    while (!SaveDataParseQuite_) {

        /* 获取一次原始数据 */
        if (!rawDataQueue_->wait_for(tmpData, 100)) {
            continue;
        } 

        // TODO: 数据解析  存储板过来的数据协议和上位机是不一样的，需要转换




    }

    FWLOG_INFO("SaveDataParseThread Exit...");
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
                continue;
            }

        } else {
            FWLOG_ERROR("Can't find %04X match callback functin!", protocolData.cmdId);
            continue;
        }
    }

}

/**
 * @brief 开始记录
 * @param [in] data: 协议数据
 */
void ComputeDeviceSave::SaveRecordStart(UpperDataProtocolType_t &data, void *userData)
{

}


/**
 * @brief 停止记录
 * @param [in] data: 协议数据
 */
void ComputeDeviceSave::SaveRecordStop(UpperDataProtocolType_t &data, void *userData)
{

}

/**
 * @brief 删除文件
 * @param [in] data: 协议数据
 */
void ComputeDeviceSave::SaveDeleteFile(UpperDataProtocolType_t &data, void *userData)
{

}

/**
 * @brief 获取文件列表
 * @param [in] data: 协议数据
 */
void ComputeDeviceSave::SaveGetFileList(UpperDataProtocolType_t &data, void *userData)
{

}

/**
 * @brief AI板记录控制
 * @param [in] data: 协议数据
 */
void ComputeDeviceSave::SaveAiRecordCtrl(UpperDataProtocolType_t &data, void *userData)
{

}


