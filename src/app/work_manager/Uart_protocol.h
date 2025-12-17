#ifndef _UART_PROTOCOL_H_
#define _UART_PROTOCOL_H_

#include "duart.h"
#include "net_tcp_n.h"
#include "u_single.h"
#include "cmd_analysis.h"

class InterFace_Protocol
{
public:

    InterFace_Protocol(){

    }

    ~InterFace_Protocol(){
        if(duart)
            delete duart;
    }

    void init(int baud_);

    void Request_InterFace_head_proc(char *msg, int recv_len, int* vaild_len);

    void Request_InterFace_vaild_proc(char * msg, int recv_len, PortConfig cfg);

    void ProcMessage(char *msg, int data_len);

    void Uart_cmd_send();

    int Select_Photo(int index);




private:
    hardware::Duart *duart;
    int baud;
    Request_InterFace_proc last_hdr_{};
    DECLARE_SINGLETON(InterFace_Protocol)
};








#endif
