#ifndef __CMD_H_
#define __CMD_H_

#include <string>
#include <map>
#include "common.h"
#include "config_typedef.h"
#include "fw_log.hpp"
const int CMD_CODE = 0x03CCF0FF;
const int RES_CODE = 0x05CCF0FF;

const int MESSAGE_HEAD_SIZE = 20;

#if DEBUG_HEAD_MODE
typedef struct Response_ {
	int cmd_code;
	int length;
	unsigned short count;
	unsigned short index;
	unsigned int crc;
	unsigned short ori_index;
	unsigned short des_index;
}Response;

typedef struct Request_ {//
	int cmd_code;         // 命令同步字
	int length;           // 命令数据长度
	unsigned short count; // 命令计数器
	unsigned short index; // 命令类型
	unsigned int crc;   // 校验和
	unsigned short ori_index;
	unsigned short des_index;
}Request;

#else
typedef struct Response_ {
	int cmd_code;
	int length;
	unsigned short count;
	unsigned short index;
	unsigned int crc;
}Response;

typedef struct Request_ {
	int cmd_code;         // 命令同步字
	int length;           // 命令数据长度
	unsigned short count; // 命令计数器
	unsigned short index; // 命令类型
	unsigned int crc;   // 校验和
}Request;
#endif

typedef std::map<int,std::string> typedef_map_int_string;
class ClassRequest {
	public:
		ClassRequest(Request * request){ request_=request; }
		~ClassRequest(){ if(request_){request_=NULL;} }
		int GetCount(){ return request_->count; }
		int GetPayloadSize(){ return request_->length; }
		int GetPayload(void * dest,int offset,int size){
			if(offset+size > GetPayloadSize() )return -1;
			char * payload_addr = (char *)(request_+1);
			memcpy(dest,payload_addr+offset,size);return 0;
		}
		void * GetPayloadAddr(void){ return (void *)(request_+1); }
	private:
		ClassRequest();
		Request * request_;
};
class ClassResponse {
	public:
		ClassResponse(int payload_size) { 
			response_ = (Response *)malloc(sizeof(Response)+payload_size);
			if(response_!=NULL) {
				memset(response_,0,sizeof(Response)+payload_size);
				response_->length = htonl(payload_size);
				response_->cmd_code=htonl(RES_CODE);
			}else{ assert(0); }		
		}
		~ClassResponse(){ if(response_){ free(response_); } response_=NULL; }

		int WriteType(unsigned short status){ response_->index = htons(status); return 0; }
		int WriteReqcode(){ response_->cmd_code = htonl(CMD_CODE);return 0; }
		int WriteCount(int count){ response_->count=htons(count); return 0; }
		int GetResSize(void){ return sizeof(Response)+response_->length; }    
		int WritePayload(void * source, int offset, int size){
			ASSERT(response_);
			if (response_->length < (unsigned int)(offset + size)) {
				FWLOG_ERROR("WritePayload  out of buffer size !!!!!!!");
				return FAIL;
			}

			char *payload_addr = (char *)(response_ + 1);

			memcpy(payload_addr + offset, source, size);
//可以尝试采用结构体相应的描述符来进行填充
    		return OK;		
		}
		#if DEBUG_HEAD_MODE
		int WriteIndex(u_int16_t ori_index, u_int16_t des_index){response_->ori_index=htons(ori_index); response_->des_index=htons(des_index);return 0; }
		#endif
		#if DEBUG_HEAD_MODE
		#else
		#endif

		Response * GetResponse(){ return response_; }
	private:
		ClassResponse();
		Response *response_; 
};

#endif /* __CMD_H_ */