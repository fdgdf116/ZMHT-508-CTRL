/**
 * @file    sensor_device_geosun.cpp
 * @brief   际上导航传感器设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */


#include "sensor_device_geosun.hpp"
#include "thread.hpp"
#include "work_manager.hpp"
#include "config_manager.hpp"
#include "net_tools.hpp"
#include "misc_tools.hpp"

#include <chrono>
#include <functional>
#include <sstream>



static inline bool ensure_size(const std::vector<uint8_t>& v, size_t need, const char* tag) {
    if (v.size() < need) {
        FWLOG_ERROR("%s frame too small: %zu < %zu", tag, v.size(), need);
        return false;
    }
    return true;
}

/**
 * @brief 构造函数
 */
SensorDeviceGeosun::SensorDeviceGeosun() : GeosunMongoosePoll_(nullptr), 
                                        GeosunMongoosePollQuite_(true),
                                        GeosunDataParse_(nullptr),
                                        GeosunDataParseQuite_(true)
{
    manufacturer = "Geosun";
    model = "gSpin310";
    version = "";
    sn = "";
    type = DEVICE_SENOR;

    rawDataQueue_ = std::make_unique<BlockQueue<GeosunDataType_t>>(GEOSUN_RAW_DATA_QUEUE_SIZE);
    if (!rawDataQueue_) {
        FWLOG_ERROR("rawDataQueue_ make failed!");
    }


    rawDataParseVector_ = std::make_unique<std::vector<char>>();
    if (!rawDataParseVector_) {
        FWLOG_ERROR("rawDataParseVector_ make failed!");
    }
    rawDataParseVector_->reserve(GEOSUN_RAW_DATA_PARSE_VECTOR_SIZE);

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
        ret = GetIpAddrForInterface(netConfig.geosun_pos.NIC.c_str(), hostIp);
        if (ret != FW_SUCCESS) {
            FWLOG_ERROR("Get host ip failed, from %s interface!", HOST_NET_INTERFACE_NAME);
            ret = FW_ERROR;
            break;
        } else {
            device_.ip = hostIp;
            device_.port = netConfig.geosun_pos.ListenPosDataPort;
            device_.peerConnect = nullptr;
        }


        /* 创建Geosun Mongoose轮询线程 */
        GeosunMongoosePoll_ = new std::thread(std::bind(&SensorDeviceGeosun::GeosunMongoosePollThread, this));
        if (!GeosunMongoosePoll_) {
            FWLOG_ERROR("Thread GeosunMongoosePollThread create failed!");
            ret = FW_ERROR;
            break;
        } else {
            GeosunMongoosePollQuite_ = false;
        }


        /* 创建Geosun数据解析线程 */
        GeosunDataParse_ = new std::thread(std::bind(&SensorDeviceGeosun::GeosunDataParseThread, this));
        if (!GeosunDataParse_) {
            FWLOG_ERROR("Thread GeosunDataParseThread create failed!");
            ret = FW_ERROR;
            break;
        } else {
            GeosunDataParseQuite_ = false;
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
    GeosunDataParseQuite_ = true;
    DestoryThread(GeosunMongoosePoll_);
    DestoryThread(GeosunDataParse_);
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

            if (userPtr->rawDataQueue_) {
                userPtr->rawDataQueue_->push_back(data);
            } else {
                FWLOG_ERROR("GeosunMgHandler push back failed, rawDataQueue is nullptr!");
            }

        }
        mg_iobuf_del(&c->recv, 0, msg->len);

    } else if (ev == MG_EV_CLOSE) {
        /* 关闭连接 */
        FWLOG_INFO("GeosunMgHandler close connect");
    } else if (ev == MG_EV_ERROR) {
        /* 错误事件 */
        FWLOG_ERROR("GeosunMgHandler event error:%s", (char *)ev_data);
    }
}


/**
 * @brief Geosun 数据解析线程
 */
void SensorDeviceGeosun::GeosunDataParseThread(void)
{

    FWLOG_INFO("GeosunDataParseThread Enter...");

    GeosunDataType_t rawTmpData = {0};

    std::vector<uint8_t> frameData;

    // UpperDataProtocolType_t protocolData = {0};
    UpperDataProtocolType_t protocolData = {0};
    while (!GeosunDataParseQuite_) {

        std::vector<uint8_t> needframe;
        /* 获取一次原始数据 */
        if (!rawDataQueue_->wait_for(rawTmpData, 100)) {
            continue;
        } 

        /* 原始数据追加写入缓冲 */
        rawDataParseVector_->insert(rawDataParseVector_->end(), rawTmpData.rawData, rawTmpData.rawData + rawTmpData.len);

        while (FindOnePacketData(frameData))
        {
            uint16_t mesType = (((uint8_t)frameData.at(3)) << 8) | ((uint8_t)frameData.at(2));

            switch ((GeosunMessageType_e)mesType) {
                // TODO: 确定下需要哪些数据在解析
                case GEOSUN_MES_TYPE_GNSS_RAW:
                    needframe = analyse_GNSS(frameData);
                    break;
                case GEOSUN_MES_TYPE_WS_RAW:
                    needframe = analyse_Ws(frameData);
                    break;
                case GEOSUN_MES_TYPE_GNSS_FORMAT:
                    needframe = analyse_GNSSFormat(frameData);
                    break;
                case GEOSUN_MES_TYPE_IMU_FORMAT:
                    needframe = analyse_ImuFormat(frameData);
                    break;
                case GEOSUN_MES_TYPE_WS_FORAMT:
                    needframe = analyse_WsFormat(frameData); 
                    break;
                case GEOSUN_MES_TYPE_POS_RES:
                    needframe = analyse_PosResult(frameData);
                    break;
                default: break;
                
            }
            protocolData.head = (frameData[1] << 8) | frameData[0];
            protocolData.cmdId = (frameData[3] << 8) | frameData[2];
            protocolData.len = (frameData[5] << 8) | frameData[4];
            if(mesType == GEOSUN_MES_TYPE_WS_RAW || mesType == GEOSUN_MES_TYPE_GNSS_FORMAT || mesType == GEOSUN_MES_TYPE_POS_RES){
                protocolData.frame = needframe;
                
                protocolData.devId = DEVICE_ID_IF1_BOARD;
                WorkManager::GetInstance()->SetProtocolData(protocolData, WORK_MANAGER_TYPE_DATA);

                protocolData.devId = DEVICE_ID_IF2_BOARD;
                WorkManager::GetInstance()->SetProtocolData(protocolData, WORK_MANAGER_TYPE_DATA);

                protocolData.devId = DEVICE_ID_IF3_BOARD;
                WorkManager::GetInstance()->SetProtocolData(protocolData, WORK_MANAGER_TYPE_DATA);
            }
            
            // 把GNSS数据路由给主控板一份,用于计算外触发行周期参数
            if (mesType == GEOSUN_MES_TYPE_GNSS_FORMAT) {
                protocolData.frame = needframe;
                
                protocolData.devId = DEVICE_ID_MASTER_CTRL;
                WorkManager::GetInstance()->SetProtocolData(protocolData, WORK_MANAGER_TYPE_DATA);
            }

        }


    }

    FWLOG_INFO("GeosunDataParseThread Exit...");
}


std::vector<uint8_t> SensorDeviceGeosun::analyse_GNSS(std::vector<uint8_t> frameOut)
{
    const char* TAG = "analyse_GNSS";

    if (!ensure_size(frameOut, sizeof(GeosunGnssRawDataType_t), TAG)) return {};

    GeosunGnssRawDataType_t pkt{};
    std::memcpy(&pkt, frameOut.data(), sizeof(pkt));

    if (pkt.head != GEOSUN_DATA_HEAD) {
        FWLOG_ERROR("%s head mismatch: 0x%04X", TAG, pkt.head);
        return {};
    }
    if (pkt.messageType != GEOSUN_MES_TYPE_GNSS_RAW) {
        FWLOG_ERROR("%s msgType mismatch: 0x%04X", TAG, pkt.messageType);
        return {};
    }

#if SENSOR_DEVICE_GEOSUN_DEBUG_EN
    FWLOG_INFO("=== %s ===", TAG);
    FWLOG_INFO("head        : 0x%04X", pkt.head);
    FWLOG_INFO("messageType  : 0x%04X", pkt.messageType);
    FWLOG_INFO("messageLen   : %u", pkt.messageLen);
    FWLOG_INFO("dataLen      : %u", pkt.dataLen);
    FWLOG_INFO("reserve1~3   : %u %u %u %u %u", pkt.reserve1, pkt.reserve2, pkt.reserve3[0], pkt.reserve3[1], pkt.reserve3[2]);
    FWLOG_INFO("checkSum     : 0x%04X", pkt.checkSum);

    // 打印有效原始数据（最多500）
    const uint16_t valid = (pkt.dataLen <= 500) ? pkt.dataLen : 500;
    FWLOG_INFO("pBuffer valid bytes: %u", valid);
    FWLOG_INFO_HEX((char*)pkt.pBuffer, valid);
#endif

    // 保存到类成员
    GnssData = pkt;
    return to_bytes_vec(GnssData);
}

std::vector<uint8_t> SensorDeviceGeosun::analyse_Ws(std::vector<uint8_t> frameOut)
{
    const char* TAG = "analyse_Ws";

    if (!ensure_size(frameOut, sizeof(GeosunWsRawDataType_t), TAG)) return {};

    GeosunWsRawDataType_t pkt{};
    std::memcpy(&pkt, frameOut.data(), sizeof(pkt));

    if (pkt.head != GEOSUN_DATA_HEAD) {
        FWLOG_ERROR("%s head mismatch: 0x%04X", TAG, pkt.head);
        return {};
    }
    if (pkt.messageType != GEOSUN_MES_TYPE_WS_RAW) {
        FWLOG_ERROR("%s msgType mismatch: 0x%04X", TAG, pkt.messageType);
        return {};
    }

    const auto now = std::chrono::steady_clock::now();
    constexpr auto kSyncInterval = std::chrono::minutes(1);
    if (!wsHasTimeSynced_ || (now - wsLastTimeSyncTp_) >= kSyncInterval) {
        DataTimeType_t dt{};
        dt.year = pkt.year;
        dt.month = pkt.mon;
        dt.day = pkt.day;
        dt.hour = pkt.hour;
        dt.minute = pkt.min;
        dt.second = pkt.ms / 1000;
        dt.millisecond = pkt.ms % 1000;

        if (SetSystemTimeFromStruct(&dt) != 0) {
            FWLOG_ERROR("%s sync system time failed, POS time: %04u-%02u-%02u %02u:%02u:%02u.%03u",
                        TAG, pkt.year, pkt.mon, pkt.day, pkt.hour, pkt.min, pkt.ms / 1000, pkt.ms % 1000);
        }
        wsLastTimeSyncTp_ = now;
        wsHasTimeSynced_ = true;

    }

#if SENSOR_DEVICE_GEOSUN_DEBUG_EN
    FWLOG_INFO("=== %s ===", TAG);
    FWLOG_INFO("head        : 0x%04X", pkt.head);
    FWLOG_INFO("messageType  : 0x%04X", pkt.messageType);
    FWLOG_INFO("messageLen   : %u", pkt.messageLen);
    FWLOG_INFO("time         : %u-%02u-%02u %02u:%02u.%03u",
               pkt.year, pkt.mon, pkt.day, pkt.hour, pkt.min, pkt.ms);
    FWLOG_INFO("reserve1     : %u", pkt.reserve1);
    FWLOG_INFO("RLEnSpeed    : %u", pkt.RLEnSpeed);
    FWLOG_INFO("RREnSpeed    : %u", pkt.RREnSpeed);
    FWLOG_INFO("FLEnSpeed    : %u", pkt.FLEnSpeed);
    FWLOG_INFO("FREnSpeed    : %u", pkt.FREnSpeed);
    FWLOG_INFO("flag         : 0x%02X", pkt.flag);
    FWLOG_INFO("checkSum     : 0x%04X", pkt.checkSum);
#endif

    constexpr size_t prefix_len = offsetof(GeosunWsRawDataType_t, reserve1);
    static_assert(prefix_len == offsetof(GeosunWsRawNeedDataType_t, checkSum),
                  "prefix layout mismatch");

    std::memcpy(&WsData, &pkt, prefix_len); // 只拷到 ms

    WsData.checkSum = pkt.checkSum;
    return to_bytes_vec(WsData);
}

std::vector<uint8_t> SensorDeviceGeosun::analyse_GNSSFormat(std::vector<uint8_t> frameOut)
{
    const char* TAG = "analyse_GNSSFormat";

    if (!ensure_size(frameOut, sizeof(GeosunGnssFormatDataType_t), TAG)) return {};

    GeosunGnssFormatDataType_t pkt{};
    std::memcpy(&pkt, frameOut.data(), sizeof(pkt));

    if (pkt.head != GEOSUN_DATA_HEAD) {
        FWLOG_ERROR("%s head mismatch: 0x%04X", TAG, pkt.head);
        return {};
    }
    if (pkt.messageType != GEOSUN_MES_TYPE_GNSS_FORMAT) {
        FWLOG_ERROR("%s msgType mismatch: 0x%04X", TAG, pkt.messageType);
        return {};
    }

#if SENSOR_DEVICE_GEOSUN_DEBUG_EN
    FWLOG_INFO("=== %s ===", TAG);
    FWLOG_INFO("head        : 0x%04X", pkt.head);
    FWLOG_INFO("messageType  : 0x%04X", pkt.messageType);
    FWLOG_INFO("messageLen   : %u", pkt.messageLen);
    FWLOG_INFO("week         : %d", pkt.week);
    FWLOG_INFO("weekSecond   : %.3f", pkt.weekSecond);
    FWLOG_INFO("BLH          : [%.9f %.9f %.9f]", pkt.BLH[0], pkt.BLH[1], pkt.BLH[2]);
    FWLOG_INFO("deltaENH     : [%.3f %.3f %.3f]", pkt.deltaENH[0], pkt.deltaENH[1], pkt.deltaENH[2]);
    FWLOG_INFO("VENH         : [%.3f %.3f %.3f]", pkt.VENH[0], pkt.VENH[1], pkt.VENH[2]);
    FWLOG_INFO("deltaVENH    : [%.3f %.3f %.3f]", pkt.deltaVENH[0], pkt.deltaVENH[1], pkt.deltaVENH[2]);
    FWLOG_INFO("quality      : %d", pkt.quality);
    FWLOG_INFO("type         : %d", pkt.type);
    FWLOG_INFO("checkSum     : 0x%04X", pkt.checkSum);
#endif

    constexpr size_t hdr_len = offsetof(GensunGnssFormatNeedDataType_t, BLH);
    static_assert(hdr_len == 6, "NeedData header len unexpected");
    std::memcpy(&GnssFormatData, &pkt, hdr_len);

    constexpr size_t raw_blh_off  = offsetof(GeosunGnssFormatDataType_t, BLH);
    constexpr size_t raw_type_off = offsetof(GeosunGnssFormatDataType_t, type);
    constexpr size_t block_len = raw_type_off - raw_blh_off;

    static_assert(block_len == sizeof(double) * (3 + 3 + 3 + 3) + sizeof(int32_t),
                  "GNSS block len mismatch");

    std::memcpy(reinterpret_cast<uint8_t*>(&GnssFormatData) + offsetof(GensunGnssFormatNeedDataType_t, BLH),
                reinterpret_cast<const uint8_t*>(&pkt) + raw_blh_off,
                block_len);

    GnssFormatData.checkSum = pkt.checkSum;

    return to_bytes_vec(GnssFormatData);

    
}

std::vector<uint8_t> SensorDeviceGeosun::analyse_ImuFormat(std::vector<uint8_t> frameOut)
{
    const char* TAG = "analyse_ImuFormat";

    if (!ensure_size(frameOut, sizeof(GeosunImuFormatDataType_t), TAG)) return {};

    GeosunImuFormatDataType_t pkt{};
    std::memcpy(&pkt, frameOut.data(), sizeof(pkt));

    if (pkt.head != GEOSUN_DATA_HEAD) {
        FWLOG_ERROR("%s head mismatch: 0x%04X", TAG, pkt.head);
        return {};
    }
    if (pkt.messageType != GEOSUN_MES_TYPE_IMU_FORMAT) {
        FWLOG_ERROR("%s msgType mismatch: 0x%04X", TAG, pkt.messageType);
        return {};
    }

#if SENSOR_DEVICE_GEOSUN_DEBUG_EN
    FWLOG_INFO("=== %s ===", TAG);
    FWLOG_INFO("head        : 0x%04X", pkt.head);
    FWLOG_INFO("messageType  : 0x%04X", pkt.messageType);
    FWLOG_INFO("messageLen   : %u", pkt.messageLen);
    FWLOG_INFO("week         : %d", pkt.week);
    FWLOG_INFO("weekSecond   : %.3f", pkt.weekSecond);
    FWLOG_INFO("Gyro         : [%.6f %.6f %.6f]", pkt.GyroX, pkt.GyroY, pkt.GyroZ);
    FWLOG_INFO("Acc          : [%.6f %.6f %.6f]", pkt.AccX, pkt.AccY, pkt.AccZ);
    FWLOG_INFO("checkSum     : 0x%04X", pkt.checkSum);
#endif

    ImuFormatData = pkt;
    return to_bytes_vec(ImuFormatData);
}

std::vector<uint8_t> SensorDeviceGeosun::analyse_WsFormat(std::vector<uint8_t> frameOut)
{
    const char* TAG = "analyse_WsFormat";

    if (!ensure_size(frameOut, sizeof(GeosunWsFormatDataType_t), TAG)) return {};

    GeosunWsFormatDataType_t pkt{};
    std::memcpy(&pkt, frameOut.data(), sizeof(pkt));

    if (pkt.head != GEOSUN_DATA_HEAD) {
        FWLOG_ERROR("%s head mismatch: 0x%04X", TAG, pkt.head);
        return {};
    }
    if (pkt.messageType != GEOSUN_MES_TYPE_WS_FORAMT) {
        FWLOG_ERROR("%s msgType mismatch: 0x%04X", TAG, pkt.messageType);
        return {};
    }

#if SENSOR_DEVICE_GEOSUN_DEBUG_EN
    FWLOG_INFO("=== %s ===", TAG);
    FWLOG_INFO("head        : 0x%04X", pkt.head);
    FWLOG_INFO("messageType  : 0x%04X", pkt.messageType);
    FWLOG_INFO("messageLen   : %u", pkt.messageLen);
    FWLOG_INFO("week         : %d", pkt.week);
    FWLOG_INFO("weekSecond   : %.3f", pkt.weekSecond);
    FWLOG_INFO("Velocity     : RL=%.3f RR=%.3f FL=%.3f FR=%.3f",
               pkt.RLVelocity, pkt.RRVelocity, pkt.FLVelocity, pkt.FRVelocity);
    FWLOG_INFO("flag         : 0x%02X", pkt.flag);
    FWLOG_INFO("checkSum     : 0x%04X", pkt.checkSum);
#endif

    WsFormatData = pkt;
    return to_bytes_vec(WsFormatData);
}

std::vector<uint8_t> SensorDeviceGeosun::analyse_PosResult(std::vector<uint8_t> frameOut)
{
    const char* TAG = "analyse_PosResult";

    if (!ensure_size(frameOut, sizeof(GeosunPosResultDataType_t), TAG)) return {};

    GeosunPosResultDataType_t pkt{};
    std::memcpy(&pkt, frameOut.data(), sizeof(pkt));

    if (pkt.head != GEOSUN_DATA_HEAD) {
        FWLOG_ERROR("%s head mismatch: 0x%04X", TAG, pkt.head);
        return {};
    }
    if (pkt.messageType != GEOSUN_MES_TYPE_POS_RES) {
        FWLOG_ERROR("%s msgType mismatch: 0x%04X", TAG, pkt.messageType);
        return {};
    }

#if SENSOR_DEVICE_GEOSUN_DEBUG_EN
    FWLOG_INFO("=== %s ===", TAG);
    FWLOG_INFO("head        : 0x%04X", pkt.head);
    FWLOG_INFO("messageType  : 0x%04X", pkt.messageType);
    FWLOG_INFO("messageLen   : %u", pkt.messageLen);
    FWLOG_INFO("week         : %d", pkt.week);
    FWLOG_INFO("weekSecond   : %.3f", pkt.weekSecond);
    FWLOG_INFO("Type         : %d", pkt.Type);
    FWLOG_INFO("Lon/Lat/H    : %.9f %.9f %.3f", pkt.Longitude, pkt.Latitude, pkt.Height);
    FWLOG_INFO("DeltaENH     : [%.3f %.3f %.3f]", pkt.DeltaENH[0], pkt.DeltaENH[1], pkt.DeltaENH[2]);
    FWLOG_INFO("Ve/Vn/Vu     : [%.3f %.3f %.3f]", pkt.Ve, pkt.Vn, pkt.Vu);
    FWLOG_INFO("DeltaVENH    : [%.3f %.3f %.3f]", pkt.DeltaVENH[0], pkt.DeltaVENH[1], pkt.DeltaVENH[2]);
    FWLOG_INFO("PRY          : Pitch=%.3f Roll=%.3f Yaw=%.3f", pkt.Pitch, pkt.Roll, pkt.Yaw);
    FWLOG_INFO("DeltaPRY     : [%.3f %.3f %.3f]", pkt.DeltaPRY[0], pkt.DeltaPRY[1], pkt.DeltaPRY[2]);
    FWLOG_INFO("NSV1/NSV2    : %u %u", pkt.NSV1, pkt.NSV2);
    FWLOG_INFO("GnssState    : %u", pkt.GnssState);
    FWLOG_INFO("checkSum     : 0x%04X", pkt.checkSum);
#endif

    //PosResultData = pkt;
    constexpr size_t hdr_len = offsetof(GeosunPosResultNeedDataType_t, Longitude);
    static_assert(hdr_len == 6, "NeedData header len unexpected");
    std::memcpy(&PosResultData, &pkt, hdr_len);

    constexpr size_t raw_longitude_off  = offsetof(GeosunPosResultDataType_t, Longitude);
    constexpr size_t raw_deltapry_off = offsetof(GeosunPosResultDataType_t, DeltaPRY);
    constexpr size_t block_len = raw_deltapry_off - raw_longitude_off;

    static_assert(block_len == sizeof(double) * (1 + 1 + 1 + 3 + 1 + 1 + 1 + 3 + 1 + 1 + 1),
                  "Pos block len mismatch");

    std::memcpy(reinterpret_cast<uint8_t*>(&PosResultData) + offsetof(GeosunPosResultNeedDataType_t, Longitude),
                reinterpret_cast<const uint8_t*>(&pkt) + raw_longitude_off,
                block_len);

    PosResultData.checkSum = pkt.checkSum;
    return to_bytes_vec(PosResultData);

}



/**
 * @brief 缓冲区中寻找一包完整数据
 * @param [out] frameOut: 完整帧数据
 * @return bool
 * @retval true: 存在完整数据
 * @retval false: 不存在完整数据
 */
bool SensorDeviceGeosun::FindOnePacketData(std::vector<uint8_t> &frameOut)
{
#define GEOSUN_DATA_MIN_LEN                     (6)     /**<  GEOSUN 数据最小长度,目的寻找出帧头和数据长度字段 */
    bool ret = false;
    char hightBit = 0;
    char lowBit = 0;

    frameOut.clear();
 
    while (1)
    {   

        if (rawDataParseVector_->size() < GEOSUN_DATA_MIN_LEN) {
            // 缓冲区字节数量小于最小字节，退出等待下一轮
            ret = false;
            break;
        } 

        uint16_t head = (((uint8_t)rawDataParseVector_->at(1)) << 8) | ((uint8_t)rawDataParseVector_->at(0));
        if (head != GEOSUN_DATA_HEAD) {
            // 帧头不正确,踢出一个字节
            rawDataParseVector_->erase(rawDataParseVector_->begin());
            continue; 
        }

        uint8_t len = (((uint8_t)rawDataParseVector_->at(5)) << 8) | ((uint8_t)rawDataParseVector_->at(4));

        if (rawDataParseVector_->size() < (len + 6)) {
            // 缓冲区字节数量不满足len要求，退出等待下一轮
            ret = false;
            break;
        }

        // 拆出完整一帧
        frameOut.assign(rawDataParseVector_->begin(), rawDataParseVector_->begin() + len + 6);
        rawDataParseVector_->erase(rawDataParseVector_->begin(), rawDataParseVector_->begin() + len + 6);
        ret = true;
        break;

    }

    return ret;
}




