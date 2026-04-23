/**
 * @file    sensor_device_geosun.hpp
 * @brief   际上导航传感器设备类文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#ifndef SENSOR_DEVICE_GEOSUN_HPP_
#define SENSOR_DEVICE_GEOSUN_HPP_

#include "sensor_device.hpp"

#include "app_config.h"
#include "mongoose.h"
#include "block_queue.hpp"

#include <chrono>
#include <thread>
#include <atomic>


#define SENSOR_DEVICE_GEOSUN_DEBUG_EN               (0)     /**< POS 调试打印开关 */

#define GEOSUN_RAW_DATA_BUF_SIZE                    (1024)  /**< 原始数据buf大小 */
#define GEOSUN_RAW_DATA_QUEUE_SIZE                  (10)    /**< 原始数据队列深度 */
#define GEOSUN_RAW_DATA_PARSE_VECTOR_SIZE           (1024 * 2)  /**< 原始数据解析向量深度 */

#define GEOSUN_DATA_HEAD                            (0xAAAA)    /**< Geosun数据帧头 */

#pragma pack(push, 1)
/**
 * @brief POS设备结构体
 * @note 存放POS设备Net相关参数
 */
typedef struct GeosunDeviceType_t {
    struct mg_mgr mgr;                      /**< Mongoose 句柄 */
    struct mg_connection *connect;          /**< Mongoose 连接句柄 */
    struct mg_connection *peerConnect;      /**< Mongoose 对端连接句柄 */
    std::string ip;                         /**< 设备IP */
    std::string port;                       /**< 设备Port */
}GeosunDeviceType_t; 

/**
 * @brief POS数据包结构体
 */
typedef struct GeosunDataType_t {
   char rawData[GEOSUN_RAW_DATA_BUF_SIZE];   /**< 原始数据 */
   size_t len;                              /**< 数据长度 */
}GeosunDataType_t;

/**
 * @brief Geosun GNSS原始数据结构体
 */
typedef struct GeosunGnssRawDataType_t {
    uint16_t head;                          /**< 帧头 0xAAAA */
    uint16_t messageType;                   /**< 消息类型 0x06 */
    uint16_t messageLen;                    /**< 消息长度,去除 head messageType messageLen 的总长度*/
    uint16_t dataLen;                       /**< 发送原始数据长度，指pBuffer有效数据长度  */
    uint8_t pBuffer[500];                   /**< GNSS原始数据，不足补零 */
    uint16_t reserve1;                      /**< 保留位 */
    uint16_t reserve2;                      /**< 保留位 */
    uint16_t reserve3[3];                   /**< 保留位 */
    uint16_t checkSum;                      /**< 校验 */
}GeosunGnssRawDataType_t;


/**
 * @brief Geosun WS原始数据结构体
 */
typedef struct GeosunWsRawDataType_t {
    uint16_t head;                          /**< 帧头 0xAAAA */
    uint16_t messageType;                   /**< 消息类型 0x05 */
    uint16_t messageLen;                    /**< 消息长度,去除 head messageType messageLen 的总长度*/
    uint16_t year;                          /**< 年 */
    uint8_t mon;                            /**< 月 */
    uint8_t day;                            /**< 日 */
    uint8_t hour;                           /**< 时 */
    uint8_t min;                            /**< 分 */
    uint16_t ms;                            /**< 毫秒 */
    uint16_t reserve1;                      /**< 保留位 */
    uint32_t RLEnSpeed;                     /**< 左后脉冲计数 */
    uint32_t RREnSpeed;                     /**< 右后脉冲计数 */
    uint32_t FLEnSpeed;                     /**< 左前脉冲计数 */
    uint32_t FREnSpeed;                     /**< 右后脉冲计数 */
    uint8_t flag;                           /**< 4个WS数据有效标志 */
    uint8_t reserverArr[5];                 /**< 保留位 */
    uint16_t checkSum;                      /**< 校验 */   
}GeosunWsRawDataType_t;

typedef struct GeosunWsRawNeedDataType_t_ {
    uint16_t head;                          /**< 帧头 0xAAAA */
    uint16_t messageType;                   /**< 消息类型 0x05 */
    uint16_t messageLen;                    /**< 消息长度,去除 head messageType messageLen 的总长度*/
    uint16_t year;                          /**< 年 */
    uint8_t mon;                            /**< 月 */
    uint8_t day;                            /**< 日 */
    uint8_t hour;                           /**< 时 */
    uint8_t min;                            /**< 分 */
    uint16_t ms;                            /**< 毫秒 */
    uint16_t checkSum;                      /**< 校验 */
}GeosunWsRawNeedDataType_t;


/**
 * @brief Geosun GNSS格式数据结构体
 */
typedef struct GeosunGnssFormatDataType_t {
    uint16_t head;                          /**< 帧头 0xAAAA */
    uint16_t messageType;                   /**< 消息类型 0x0106 ? 0d106 */
    uint16_t messageLen;                    /**< 消息长度,去除 head messageType messageLen 的总长度*/
    uint16_t reserve1;                      /**< 保留位 */
    int32_t  week;                          /**< GPST week */
    int32_t  reserve2;                      /**< 保留位 */
    double   weekSecond;                    /**< GPST second */
    double   BLH[3];                        /**< 纬经高 */
    double   deltaENH[3];                   /**< 东北天位置标准差 */
    double   VENH[3];                       /**< 东北天速度 */
    double   deltaVENH[3];                  /**< 东北天速度标准差 */
    int32_t  quality;                       /**< 定位质量 */
    int32_t  type;                          /**< 定位类型 */
    int32_t  reserve3;                      /**< 保留位 */
    uint16_t reserve4;                      /**< 保留位 */
    uint16_t checkSum;                      /**< 校验 */
}GeosunGnssFormatDataType_t;


typedef struct GensunGnssFormatNeedDataType_t_ {
    uint16_t head;                          /**< 帧头 0xAAAA */
    uint16_t messageType;                   /**< 消息类型 0x0106 ? 0d106 */
    uint16_t messageLen;                    /**< 消息长度,去除 head messageType messageLen 的总长度*/
    double   BLH[3];                        /**< 纬经高 */
    double   deltaENH[3];                   /**< 东北天位置标准差 */
    double   VENH[3];                       /**< 东北天速度 */
    double   deltaVENH[3];                  /**< 东北天速度标准差 */
    int32_t  quality;                       /**< 定位质量 */
    uint16_t checkSum;                      /**< 校验 */
}GensunGnssFormatNeedDataType_t;

/**
 * @brief Geosun IMU格式数据结构体
 */
typedef struct GeosunImuFormatDataType_t {
    uint16_t head;                          /**< 帧头 0xAAAA */
    uint16_t messageType;                   /**< 消息类型 0x0107 ? 0d107 */
    uint16_t messageLen;                    /**< 消息长度,去除 head messageType messageLen 的总长度*/
    uint16_t reserve1;                      /**< 保留位 */
    int32_t  week;                          /**< GPST week */
    int32_t  reserve2;                      /**< 保留位 */
    double   weekSecond;                    /**< GPST second */
    double   GyroX;                         /**< X轴陀螺 */
    double   GyroY;                         /**< Y轴陀螺 */
    double   GyroZ;                         /**< Z轴陀螺 */
    double   AccX;                          /**< X轴加速度 */
    double   AccY;                          /**< Y轴加速度 */
    double   AccZ;                          /**< Z轴加速度 */
    int32_t  reserve3;                      /**< 保留位 */
    uint16_t reserve4;                      /**< 保留位 */
    uint16_t checkSum;                      /**< 校验 */
}GeosunImuFormatDataType_t;


/**
 * @brief Geosun WS格式数据结构体
 */
typedef struct GeosunWsFormatDataType_t {
    uint16_t head;                          /**< 帧头 0xAAAA */
    uint16_t messageType;                   /**< 消息类型 0x0105 ? 0d105 */
    uint16_t messageLen;                    /**< 消息长度,去除 head messageType messageLen 的总长度*/
    uint16_t reserve1;                      /**< 保留位 */
    int32_t  week;                          /**< GPST week */
    int32_t  reserve2;                      /**< 保留位 */
    double   weekSecond;                    /**< GPST second */
    double   RLVelocity;                    /**< 左后轮速 */
    double   RRVelocity;                    /**< 右后轮速 */
    double   FLVelocity;                    /**< 左前轮速 */
    double   FRVelocity;                    /**< 左前轮速 */
    uint8_t  flag;                          /**< ws数据有效标志 */
    uint8_t  reserve3[5];                   /**< 保留位 */
    uint16_t checkSum;                      /**< 校验 */
}GeosunWsFormatDataType_t;

/**
 * @brief Geosun POS结果数据结构体
 */
typedef struct GeosunPosResultDataType_t {
    uint16_t head;                          /**< 帧头 0xAAAA */
    uint16_t messageType;                   /**< 消息类型 0x0208 ? 0d208 */
    uint16_t messageLen;                    /**< 消息长度,去除 head messageType messageLen 的总长度*/
    uint16_t reserve1;                      /**< 保留位 */
    int32_t  week;                          /**< GPST week */
    int32_t  reserve2;                      /**< 保留位 */
    double   weekSecond;                    /**< GPST second */
    int32_t  Type;                          /**< 定位类型 */
    int32_t  reserve3;                      /**< 保留位 */
    double   Longitude;                     /**< 经度 */
    double   Latitude;                      /**< 纬度 */
    double   Height;                        /**< 高度 */
    double   DeltaENH[3];                   /**< 位置标准差 */
    double   Ve;				            /**< 东向速度，单位（米/秒）*/
	double   Vn;				            /**< 北向速度，单位（米/秒）*/
	double   Vu;				            /**< 天向速度，单位（米/秒） */
	double   DeltaVENH[3];		            /**< speed standard deviation: m/s */
    double   Pitch;                         /**< 俯仰角 */
    double   Roll;                          /**< 横滚角 */
    double   Yaw;                           /**< 航偏角 */
    double   DeltaPRY[3];                   /**< 欧拉角标准差 */
    uint8_t  NSV1;                          /**< 主天线 1 卫星数 */
    uint8_t  NSV2;                          /**< 副天线 1 卫星数 */
    uint8_t  GnssState;                     /**< GNSS定位状态 */
    uint8_t  reserve4;                      /**< 保留位 */
    uint32_t reserve5;                      /**< 保留位 */
    uint32_t reserve6;                      /**< 保留位 */
    uint16_t reserve7;                      /**< 保留位 */
    uint16_t checkSum;                      /**< 校验 */
}GeosunPosResultDataType_t;

typedef struct GeosunPosResultNeedDataType_t_ {
    uint16_t head;                          /**< 帧头 0xAAAA */
    uint16_t messageType;                   /**< 消息类型 0x0208 ? 0d208 */
    uint16_t messageLen;                    /**< 消息长度,去除 head messageType messageLen 的总长度*/
    double   Longitude;                     /**< 经度 */
    double   Latitude;                      /**< 纬度 */
    double   Height;                        /**< 高度 */
    double   DeltaENH[3];                   /**< 位置标准差 */
    double   Ve;				            /**< 东向速度，单位（米/秒）*/
	double   Vn;				            /**< 北向速度，单位（米/秒）*/
	double   Vu;				            /**< 天向速度，单位（米/秒） */
	double   DeltaVENH[3];		            /**< speed standard deviation: m/s */
    double   Pitch;                         /**< 俯仰角 */
    double   Roll;                          /**< 横滚角 */
    double   Yaw;                           /**< 航偏角 */
    uint16_t checkSum;                      /**< 校验 */
}GeosunPosResultNeedDataType_t;
/**
 * @brief Geosun 消息类型枚举
 * @todo 需要确认这些值是10进制还是16进制
 */
typedef enum GeosunMessageType_e {
    GEOSUN_MES_TYPE_GNSS_RAW        = 0x0006,       /**< GNSS原始数据 */
    GEOSUN_MES_TYPE_WS_RAW          = 0x0005,       /**< WS原始数据 */
    GEOSUN_MES_TYPE_GNSS_FORMAT     = 0x006A,       /**< GNSS格式数据 */
    GEOSUN_MES_TYPE_IMU_FORMAT      = 0x006B,       /**< IMU格式数据 */
    GEOSUN_MES_TYPE_WS_FORAMT       = 0x0069,       /**< WS格式数据 */
    GEOSUN_MES_TYPE_POS_RES         = 0x00D0,       /**< POS结果数据 */
}GeosunMessageType_e;
#pragma pack(pop)


class SensorDeviceGeosun : public SensorDevice {
public:
    /**
     * @brief 构造函数
     */
    SensorDeviceGeosun();

    /**
     * @brief 析构函数
     */
    ~SensorDeviceGeosun();

    /**
     * @brief Open()
     * @return 参考app_config.h错误码定义
     */
    int Open() override;
    
    /**
     * @brief Close()
     * @return 参考app_config.h错误码定义
     */
    int Close() override;
    
    /**
     * @brief Read()
     * @param [out] buf: 读取数据缓冲区
     * @param [in] len: 缓冲区大小
     * @return 参考app_config.h错误码定义
     */
    int Read(void *buf, size_t len, int timeout) override;

    /**
     * @brief Write()
     * @param [in] buf: 写入数据缓冲区
     * @param [in] len: 缓冲区大小
     * @return 参考app_config.h错误码定义
     */
    int Write(void *buf, size_t len, int timeout) override;

    /**
     * @brief Ctrl()
     * @return 参考app_config.h错误码定义
     */
    int Ctrl(uint8_t cmd, void *argv, int len) override;

private:
    /**
     * @brief Geosun Mongoose轮询线程
     */
    void GeosunMongoosePollThread(void);

    /**
     * @brief POS Mongoose事件处理函数
     * @param [in] c: 连接对象句柄
     * @param [in] ev: 事件类型
     * @param [in] ev_data: 事件相关数据
     * @param [in] fn_data: 用户指针
     */
    static void GeosunMgHandler(struct mg_connection *c, int ev, void *ev_data, void *fn_data);


    /**
     * @brief Geosun 数据解析线程
     */
    void GeosunDataParseThread(void);

    /**
     * @brief 缓冲区中寻找一包完整数据
     * @param [out] frameOut: 完整帧数据
     * @return bool
     * @retval true: 存在完整数据
     * @retval false: 不存在完整数据
     */
    bool FindOnePacketData(std::vector<uint8_t> &frameOut);


    std::vector<uint8_t> analyse_GNSS(std::vector<uint8_t> frameOut);
    std::vector<uint8_t> analyse_Ws(std::vector<uint8_t> frameOut);
    std::vector<uint8_t> analyse_GNSSFormat(std::vector<uint8_t> frameOut);
    std::vector<uint8_t> analyse_ImuFormat(std::vector<uint8_t> frameOut);
    std::vector<uint8_t> analyse_WsFormat(std::vector<uint8_t> frameOut);
    std::vector<uint8_t> analyse_PosResult(std::vector<uint8_t> frameOut);


private:
    GeosunDeviceType_t device_;             /**< POS 设备结构体 */

    std::thread *GeosunMongoosePoll_;       /**< POS Mongoose轮询线程句柄 */
    std::atomic<bool> GeosunMongoosePollQuite_; /**< POS Mongoose轮询线程退出标志 */

    std::thread *GeosunDataParse_;          /**< POS 数据解析线程句柄 */
    std::atomic<bool> GeosunDataParseQuite_; /**< POS 数据解析线程退出标志 */


    std::unique_ptr<BlockQueue<GeosunDataType_t>>    rawDataQueue_;   /**< 原始数据队列 */
    std::unique_ptr<std::vector<char>>               rawDataParseVector_;    /**< 原始数据解析向量 */


    GeosunGnssRawDataType_t GnssData;
    //GeosunWsRawDataType_t WsData;
    GeosunWsRawNeedDataType_t WsData;
    //GeosunGnssFormatDataType_t GnssFormatData;
    GensunGnssFormatNeedDataType_t GnssFormatData;
    GeosunImuFormatDataType_t ImuFormatData;
    GeosunWsFormatDataType_t WsFormatData;
    //GeosunPosResultDataType_t PosResultData;
    GeosunPosResultNeedDataType_t PosResultData;

    std::chrono::steady_clock::time_point wsLastTimeSyncTp_; /**< WS上次系统时间同步时刻(steady clock) */
    bool wsHasTimeSynced_ = false;                           /**< 是否已进行过WS时间同步 */
};


#endif
