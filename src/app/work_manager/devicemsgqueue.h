#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <chrono>
#include <unordered_map>
#include <deque>
#include <mutex>
#include <condition_variable>
#include <optional>
#include "u_single.h"

struct DeviceMsg {
    uint32_t deviceId = 0;
    uint32_t len;
    std::vector<uint8_t> payload;   // 原始内容或解析后的内容都行
};


class DeviceMsgQueue {
public:
    explicit DeviceMsgQueue()  // 0 = 不限
    {}

    void Init(size_t maxPerDevice){
        maxPerDevice_ = maxPerDevice;
    }
    // 生产者：按 deviceId 投递
    void push(uint32_t deviceId, DeviceMsg msg);

    // 消费者：阻塞等待自己的 deviceId 消息
    // 返回 false 表示 stop 或超时
    bool pop(uint32_t deviceId, DeviceMsg &out, int timeoutMs);

    // 非阻塞
    bool try_pop(uint32_t deviceId, DeviceMsg &out);

    // 停止：让所有阻塞 pop 的线程退出
    void stop();
private:
    struct Bucket {
        std::deque<DeviceMsg> q;
        std::condition_variable cv;
    };

    std::mutex mtx_;
    std::unordered_map<uint32_t, Bucket> buckets_;

    bool stopped_ = false;
    size_t maxPerDevice_ = 0;
    uint64_t globalSeq_ = 0;
    DECLARE_SINGLETON(DeviceMsgQueue)
};

