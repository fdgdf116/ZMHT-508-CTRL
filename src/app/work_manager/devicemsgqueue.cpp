#include "devicemsgqueue.h"


// 生产者：按 deviceId 投递
void DeviceMsgQueue::push(uint32_t deviceId, DeviceMsg msg) {
    std::unique_lock<std::mutex> lk(mtx_);
    if (stopped_) return;

    auto &bucket = buckets_[deviceId]; // 自动创建
    if (maxPerDevice_ > 0 && bucket.q.size() >= maxPerDevice_) {
        // 策略：丢最旧（你也可以改成丢最新 / 拒绝push / 覆盖等）
        bucket.q.pop_front();
    }
    msg.deviceId = deviceId;
    bucket.q.emplace_back(std::move(msg));
    lk.unlock();
    bucket.cv.notify_one(); // 只唤醒这个 deviceId 的等待者
}

// 消费者：阻塞等待自己的 deviceId 消息
// 返回 false 表示 stop 或超时
bool DeviceMsgQueue::pop(uint32_t deviceId, DeviceMsg &out, int timeoutMs = -1) {
    std::unique_lock<std::mutex> lk(mtx_);
    auto &bucket = buckets_[deviceId]; // 若不存在则创建一个空桶
    auto pred = [&] { return stopped_ || !bucket.q.empty(); };

    if (timeoutMs < 0) {
        bucket.cv.wait(lk, pred);
    } else {
        if (!bucket.cv.wait_for(lk, std::chrono::milliseconds(timeoutMs), pred)) {
            return false; // timeout
        }
    }

    if (stopped_) return false;
    if (bucket.q.empty()) return false;

    out = std::move(bucket.q.front());
    bucket.q.pop_front();
    return true;
}

// 非阻塞
bool DeviceMsgQueue::try_pop(uint32_t deviceId, DeviceMsg &out) {
    std::lock_guard<std::mutex> lk(mtx_);
    auto it = buckets_.find(deviceId);
    if (it == buckets_.end() || it->second.q.empty()) return false;
    out = std::move(it->second.q.front());
    it->second.q.pop_front();
    return true;
}

// 停止：让所有阻塞 pop 的线程退出
void DeviceMsgQueue::stop() {
    std::lock_guard<std::mutex> lk(mtx_);
    stopped_ = true;
    for (auto &kv : buckets_) kv.second.cv.notify_all();
}

IMPLEMENT_SINGLETON(DeviceMsgQueue)