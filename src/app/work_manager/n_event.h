#ifndef __EVENT_PORT_H_
#define __EVENT_PORT_H_
#include "u_single.h"
#include "u_thread.h"
#include "net_main.h"
#include "util.h"

#include <queue>

namespace network {
using namespace network;
using namespace std;


typedef struct node_ {
	unsigned short cmd_code;            // 头
	unsigned short count;           // 命令计数器
	unsigned int length; // 命令长度
	unsigned char dev_id; // 目的设备id
	unsigned short index;   // 指令类型
    unsigned char reserve; // 预留
	char *buf;
	unsigned char crc; // 预留
} node;

class Exception{
public:
	Exception(PortConfig * port);
	virtual ~Exception();
	int Init(PortConfig * port);
	void Send(unsigned short type,unsigned char id, const char *buf,unsigned int size);
	bool IsConnected();
	void Disconnect();
	void Deinit();
	
#if DEBUG_HEAD_MODE
	int EventMsg_tran(char * msg, int ori_port_id);
#endif
private:
	queue<node>Message_Que;
	Mutex mutex_;
	Thread exceptionthread_;
	ThreadCond cond_;
	PortConfig * port_;
	bool connected_;
	bool kill_client_;
	void SendException(Thread *thread);
	// DECLARE_SINGLETON(Exception);
};

} //namespace network

#define SEND_EVENT(TYPE, ID,fmt,...) \
	do{SendEvent(TYPE,ID,"[%s:%d:] " fmt "\n", __func__, __LINE__, ##__VA_ARGS__);}while(0)

void SendEvent(PortConfig * port, int type, int id, const char *format, ...);

namespace event{

enum {
	EVENT_IFNO = 0, // 提示
	EVENT_WARN,     // 注意
	EVENT_ERROR,    // 错误
	EVENT_PANIC,    // 严重错误
};
enum{
	/* system init */
	OPEN_DMA_ERROR = 0x0101,
	NVME_READ_ERROR = 0x0102,
	NVME_WRITE_ERROR = 0x0103,
	SPAPE_FULL = 0x0104,
	RESERVED_MEM_ERROR = 0x105,
	/* file */
	XML_NO_FOUND = 0x0201,
	INI_NO_FOUND = 0x0202,
	/* 运行状态 */
	LOSE_DMA_FREAM = 0x0401,
	CHANNEL_SEND_BYTE = 0x0402,
	FORMAT_RATE = 0x403,
	REPLAY_WORK_STATE = 0x404,
};

} // namespace event

#endif /* __EVENT_PORT_H_ */
