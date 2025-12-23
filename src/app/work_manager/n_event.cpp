#include "n_event.h"
#include "logger.h"
#include <iostream>
#include <fstream>
#include <stdarg.h>
#include "cmd_analysis.h"
#include "net_tcp_n.h"
#include "fw_log.hpp"

void SendEvent(PortConfig * port, int type, int id, const char *format, ...) {
	if (port == nullptr || port->exception == nullptr) 
	{
		FWLOG_INFO("######SendEvent nullptr");
		return;
	}

	if(format == NULL)
		port->exception->Send((unsigned short)type,id,NULL,0);
	else {
		FWLOG_INFO("Send port %d -> ip %s:%d", port->port, port->remote_ip, port->remote_port);
        char buf[512];
        va_list ap;
        va_start(ap, format);
        vsprintf(buf, format, ap);
        FWLOG_WARN("event msg: %s",buf);
        port->exception->Send((unsigned short)type,id,buf,strnlen(buf,512)+1);
        va_end(ap);
	}
}

namespace network {
using namespace event;

Exception::Exception(PortConfig * port) {
	cond_.Init();   // sem_init();
	mutex_.Init();
	connected_ = false;
	port_ = nullptr;
	Init(port);
	// printf("enter event port!!!!!!!!!!!!!!!!!!!\n");
}

Exception::~Exception() {
	/* if(NULL != exc_client_) { delete exc_client_; exc_client_=nullptr; } */
}

int Exception::Init(PortConfig * port) {
	// LOG_WARN("","event port init start !");
	bool ret = false;
	port_ = port;
	FWLOG_WARN("event port init start ! port:%d",port->remote_port);///////////

	return exceptionthread_.Run(&Exception::SendException, this);//??????
}

void Exception::Disconnect() {
	FWLOG_WARN("Exception::Disconnect");
	exceptionthread_.Interrupt();
	sleep(1);
	exceptionthread_.Kill();
}

void Exception::Deinit() {
	FWLOG_WARN("Exception::Deinit");

	exceptionthread_.Interrupt();
	exceptionthread_.Join();
}

void Exception::Send(unsigned short type,unsigned char id, const char *buf,unsigned int size) {
	node tmp = {0};
	if(size > 0) {
		tmp.buf = (char *)malloc(size);
		if(tmp.buf == NULL) {
			FWLOG_ERROR("malloc failed!");
			return;
		}
		memset(tmp.buf,0,size);
		memcpy(tmp.buf,buf,size);
	}

	// printf("=======Event send %s event msg %s size %d\r\n",buf, tmp.buf, size);
	// LOG_WARN("","Event send %s event msg %s",buf, tmp.buf);

	tmp.cmd_code = htons(EVENT_508_CODE);
	tmp.index = htons(type);
	tmp.length = htonl(size);
	tmp.dev_id = (id);

	// LOG_WARN("","Event send %s event msg %s size %d",buf, tmp.buf, size);

	MutexScopedLocker locker(mutex_);
	Message_Que.push(tmp);
	cond_.PostCond();                                   // 生产
	return;
}

bool Exception::IsConnected() {
	return connected_;
}

#if DEBUG_HEAD_MODE
int Exception::EventMsg_tran(char * msg, int ori_port_id)
{
	if(msg == NULL || port_ == nullptr) return -3;
	node *tmp = (node *)msg;
	unsigned short ori_port, des_index;
	int size = tmp->length;

	// memcpy(&ori_port,msg+offsetof(node, buf),2);
	// memcpy(&des_index,msg+offsetof(node, buf)+2,2);

	/* 	
	tmp->code = htonl(tmp->code);
	tmp->size = htonl(tmp->size);
	
	tmp->ori_index = htons(tmp->ori_index);
	tmp->des_index = htons(tmp->des_index); */
	FWLOG_INFO("Event ori_id[0x%x] cmd[0x%l] length[0x%lx] dev_id[0x%x] index[0x%x] - ",\
			port_->net_server->GetTcpManager()->configs[ori_port_id].dev_id, tmp->cmd_code, tmp->length, tmp->dev_id, tmp->index);

	if(tmp->dev_id == MINE_INDEX)
	{
		FWLOG_WARN("Event give me !!!");
		return 0;
	}

	// if(tmp->ori_index != port_->net_server->GetTcpManager()->configs[ori_port_id].dev_id)
	// {
	// 	LOG_WARN("","Event ori_index with get ori diff !!!");
	// 	return 0;
	// }

	// printf("####Event trans msg: %s \r\nsize: %d offsetof(node, buf): %d ori_port 0x%x des_index 0x%x\r\n", 
	// 	msg+offsetof(node, buf)+4, size + offsetof(node, buf), offsetof(node, buf), ori_port,des_index);
	int port_id_tar = find_portconfig(port_->net_server->GetTcpManager(), tmp->dev_id, EVENT_INDEX/*事件port组*/);
	if(port_id_tar == -1)
	{
		FWLOG_WARN("Event[0x%x] trans not find port !!!",tmp->dev_id);
		return -2;
	}	
	if(-1 == tcp_send(port_->net_server->GetTcpManager()->configs[port_id_tar].conn.fd, msg, size + offsetof(node, buf)))
	{
		FWLOG_ERROR("Event trans send failed !!!");
		return -1;
	}
	
	return 0;
}
#endif

void Exception::SendException(Thread *thread) {
	
	int ret =0; node tmp; int size =0;
	while( !exceptionthread_.IsInterrupted() ) {
		// LOG_WARN("","EVENT PORT thread 1!! %x",this);

		cond_.WaitCond(1);                           // 消费一个 定时1秒 1秒内消费完毕
		// LOG_WARN("","alive: %d conn.state: %d",tcp_is_alive(port_->conn.fd), port_->conn.state);
		if(port_ && tcp_is_alive(port_->conn.fd) && port_->conn.state == SOCKET_STATE_CONNECTED) {
			// LOG_WARN("","connected_ %d",Message_Que.empty());
			while(!Message_Que.empty()) {
				tmp = Message_Que.front();
				// LOG_WARN("","Event send MESSAGE_HEADER");
				// ret = exc_client_->Send((char*)&tmp,MESSAGE_HEADER);
				ret = tcp_send(port_->conn.fd,(char *)&tmp, PROC_508_HEAD_SIZE);

				if(ret < 0) {
					FWLOG_ERROR("send exception message header failed!");
					port_->conn.state = SOCKET_STATE_DISCONNECTED;
					break;
				}

				size = ntohl(tmp.length);

				if(size > 0) {
					// ret = exc_client_->Send(tmp.buf,size);
					// LOG_WARN("","####Event msg %s size %d",tmp.buf, size);//65 72 72 6F 72 3A 20 64 65 76 69 63 65 20 5B 30 78 34 30 20 3A 20 39 30 31 30 5D 20 69 73 20 64 69 73 63 6F 6E 6E 65 63 74 20 21 21 21 
					ret = tcp_send(port_->conn.fd,tmp.buf,size);

					if(ret == size) {
						free(tmp.buf);
						tmp.buf = NULL;
						FWLOG_WARN("Exception free %d",size);
					} else {
						FWLOG_ERROR("Event send %d,but %d actually",size,ret);
						break;
					}
				}

				{
					MutexScopedLocker locker(mutex_);  // 加大括号是为了尽快解锁
					Message_Que.pop();
				}
			}
	    }
	}

}

// IMPLEMENT_SINGLETON(Exception);
} //namespace network