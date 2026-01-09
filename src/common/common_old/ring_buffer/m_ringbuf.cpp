/**
 * Description: 
 * Author: james poul
 * Date: 2026-01-06 18:58:53
 * LastEditTime: 2026-01-08 02:04:04
 * LastEditors: james poul
 */
#include "m_ringbuf.h"
#include "logger.h"
namespace mode {

FpgaBuf::FpgaBuf(int* start, long long size, int unit_size, int alignment){
    base_addr_ = start;
    if(unit_size >= alignment){
        unit_size_ = unit_size;
    } else {
        unit_size_ = (alignment/unit_size)*unit_size;
    }
    capacity_ = size/unit_size;
    capacity_dma = capacity_;
    total_size_= capacity_*unit_size;
    consumer_index_ = 0;productor_index_ = 0;
    dma_state = 1;
}
FpgaBuf::~FpgaBuf(){

}
void FpgaBuf::ReSize(int num){
    capacity_ = num;
	total_size_= num*unit_size_;
}
void FpgaBuf::ProductorInc(int count){
    productor_index_+=count;
}
void FpgaBuf::SetDmaState(int num){
	dma_state = num;
}
void FpgaBuf::SetDmaCapacity(int num){
	capacity_dma = num;
}
void FpgaBuf::ConsumerInc(int count){
    consumer_index_+=count;
}
int* FpgaBuf::GetProductorAddr(){
	if(dma_state){
		return base_addr_ + ((productor_index_%capacity_)*unit_size_)/4;
	} else {
		return base_addr_ + ((productor_index_%capacity_dma)*unit_size_)/4;
	}
}

int FpgaBuf::GetStartAddr(){
    return ((productor_index_%capacity_)*unit_size_);
}

int* FpgaBuf::GetConsumerAddr(){
    return base_addr_ + ((consumer_index_%capacity_)*unit_size_)/4;
}
void FpgaBuf::Reset(){
    consumer_index_ = 0;productor_index_ = 0;
}
    
} /*namespace mode*/