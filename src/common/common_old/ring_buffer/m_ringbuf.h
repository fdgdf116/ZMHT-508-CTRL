/**
 * Description: 
 * Author: james poul
 * Date: 2026-01-06 18:58:53
 * LastEditTime: 2026-01-08 01:59:49
 * LastEditors: james poul
 */
#ifndef __RINGBUF_H_
#define __RINGBUF_H_
#include <atomic>

namespace mode {

class FpgaBuf {
public:
    enum{DMA_ALIGNMENT = 0x20000,};
    FpgaBuf(int* start, long long size, int unit_size, int alignment = FpgaBuf::DMA_ALIGNMENT);
	virtual ~FpgaBuf();
    void ReSize(int num);
	void ProductorInc(int count = 1);
	void ConsumerInc(int count = 1);
	int* GetProductorAddr();
	int* GetConsumerAddr();

	void SetDmaState(int num);
	void SetDmaCapacity(int num);

    int GetCapacity(){return capacity_;};
	int GetUnitSize(){return unit_size_;};
	int GetDmaCapacity(){return capacity_dma;};

	int GetFreeCount(){return capacity_ - (productor_index_ - consumer_index_);}
    void Reset();
	int GetStartAddr();
private:
	int* base_addr_;
	long long total_size_;
	int unit_size_;
	int unit_valid_size_; // 有效空间大小

	std::atomic<long long> productor_index_;
	std::atomic<long long> consumer_index_;
	long long capacity_;
	long long capacity_dma;// 有多少个unit_size_
	int dma_state;

};

} /*namespace mode*/

#endif /* __RINGBUF_H_ */