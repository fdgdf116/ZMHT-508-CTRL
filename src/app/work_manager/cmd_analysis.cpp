#include "cmd_analysis.h"
#include "net_main.h" // 包含 NetServer 类的完整定义
#include "n_event.h" // 包含 NetEvent 类的完整定义
#include "net_tcp_n.h"
#include "Uart_protocol.h"
#include "devicemsgqueue.h"
#include "fw_log.hpp"
// #include "n_cmd.h" // 包含 cmd 类的完整定义

/* 
int Deframe_head_proc(char * msg_head, int recv_len, int * vaild_len){ return 0;}
int Request_vaild_proc(char * msg, int recv_len, PortConfig cfg){ return 1;}
*/

/* (_head_proc):
    return -1 or >0, -1 is error
    in para is msg_head, recv_len
    out para is vaild_len
 */
// 将64位整数从网络字节序转换为主机字节序
uint64_t ntohll(uint64_t netlonglong)
{
#if __BYTE_ORDER == __BIG_ENDIAN
    return netlonglong;
#else
    return __bswap_64(netlonglong);
#endif
}

uint64_t htonll(uint64_t hostlonglong)
{
#if __BYTE_ORDER == __BIG_ENDIAN
    return hostlonglong;
#else
    return __bswap_64(hostlonglong);
#endif
}


/////////////////////////////////////////////////////////////Proc_508
int Request_508_head_proc(char * msg_head, int recv_len, int * vaild_len)
{
    FWLOG_INFO("Request_508_head_proc !!!");

    Request_508_proc * req_head = (Request_508_proc *)msg_head;
    req_head->cmd_code = ntohs(req_head->cmd_code);
    req_head->count = ntohs(req_head->count);
    req_head->length = ntohl(req_head->length);
    req_head->dev_id = (req_head->dev_id);
    //req_head->reserve= (req_head->reserve);
    req_head->index = ntohs(req_head->index);
    FWLOG_INFO("####head: 0x%x count: 0x%x length: 0x%x dev_id: 0x%x index: 0x%x ",\
            req_head->cmd_code, req_head->count, req_head->length, req_head->dev_id, req_head->index);
    if(req_head->cmd_code == CMD_508_CODE       || 
    //    req_head->cmd_code == EVENT_CODE     || 
    //    req_head->cmd_code == DATA_RESP_CODE ||
    //    req_head->cmd_code == DATA_CODE      || 
       req_head->cmd_code == EVENT_508_CODE) {
        if(req_head->length>0)
        {
            if( (req_head->length+recv_len) > 0x800000 ) {
                FWLOG_WARN("common_buffer is not enough!!!");
            }
            *vaild_len = req_head->length;
        }
    }
    else
    {
        //procMessage
    }
    return 1;
}

void Request_508_ProcMessage(char * msg, int map_entry_id, int ori_dev_id)
{
    Request_508_proc *request = (Request_508_proc *)msg;

    FWLOG_INFO("###########################\r\n \
        cmd: 0x%x len: 0x%x count: 0x%x index: 0x%x dev_id: 0x%x index: 0x%x \r\n data: ",\
        request->cmd_code,request->length,request->count,request->index,request->dev_id,request->index);    
    
    FWLOG_INFO_HEX(msg+PROC_508_HEAD_SIZE, request->length);
    FWLOG_INFO("###########################\r\n");
    return ;
}

int Request_508_vaild_proc(char * msg, int recv_len, PortConfig cfg)
{
    FWLOG_INFO("Request_508_vaild_proc !!!");
    Request_508_proc * req_head = (Request_508_proc *)msg;

    switch(req_head->cmd_code)
    {
        case CMD_508_CODE:
            if(req_head->dev_id == MINE_INDEX){
                if((req_head->index & 0xFF00) == 0x0200)
                {
                    FWLOG_INFO("cmd uart trans !!!");
                    cfg.net_server->Uart_Trans_msg(msg, 0, req_head->length+PROC_508_HEAD_SIZE);//注意字节序
                }
                else
                {
                    FWLOG_INFO("cmd give me !!!");
                    cfg.net_server->ProcMessage(msg, cfg.map_entry_id, cfg.dev_id, req_head->index, req_head->length, PROC_508_HEAD_SIZE);
                }
                // cfg.net_server->Request_508_ProcMessage(msg, cfg.map_entry_id, cfg.dev_id);
            }else{
                FWLOG_INFO("cmd net trans !!!");
                cfg.net_server->Net_Trans_msg(msg, req_head->dev_id, CMD_INDEX, req_head->length+PROC_508_HEAD_SIZE);
            }  
            FWLOG_INFO("服务器收到cmd数据: %s (端口 %s:%d) len: %d", msg, cfg.bind_ip, cfg.port, recv_len);
            break;
        case EVENT_508_CODE:
            FWLOG_INFO("服务器收到evnet数据: %s (端口 %s:%d) len: %d", msg+20, cfg.bind_ip, cfg.port, recv_len);
            if(cfg.exception == nullptr)
            {
                FWLOG_INFO("(端口 %s:%d)服务器事件实例为空!!! ", cfg.bind_ip, cfg.port);
            }
            else
            {
                cfg.net_server->Net_Trans_msg(msg, req_head->dev_id, EVENT_INDEX, req_head->length+PROC_508_HEAD_SIZE);
                // cfg.exception->EventMsg_tran(msg, cfg.port_id);
            }
            break;
        // case DATA_RESP_CODE:
        // case DATA_CODE:
        //     tcp_log("服务器收到data数据: %s (端口 %s:%d) len: %d", msg+20, cfg.bind_ip, cfg.port, recv_len);
        //     cfg.net_server->Trans_msg(msg, cfg.port_id, DATA_INDEX);
        //     break;
        // case CMD_RESP_CODE:
        //     tcp_log("服务器收到cmd_resp数据: %s (端口 %s:%d) len: %d", msg+20, cfg.bind_ip, cfg.port, recv_len);
        //     cfg.net_server->Trans_msg(msg, cfg.port_id, CMD_INDEX);
        //     break;
        default:
            break;
    }

    return 1;
}
/////////////////////////////////////////////////////////////Request

#if 1

int Request_head_proc(char * msg_head, int recv_len, int * vaild_len)
{
    FWLOG_INFO("Request_head_proc !!!");

    Request * req_head = (Request *)msg_head;
    req_head->cmd_code = ntohl(req_head->cmd_code);
    req_head->length = ntohl(req_head->length);
    req_head->count = ntohs(req_head->count);
    req_head->index = ntohs(req_head->index);
    req_head->crc = ntohs(req_head->crc);
    req_head->ori_index = ntohs(req_head->ori_index);
    req_head->des_index= ntohs(req_head->des_index);
    FWLOG_INFO("####head: 0x%x count: 0x%x length: 0x%x des_index: 0x%x index: 0x%x crc: 0x%x",\
            req_head->cmd_code, req_head->count, req_head->length, req_head->des_index, req_head->index, req_head->crc);

    if(req_head->cmd_code == CMD_CODE       || 
       req_head->cmd_code == EVENT_CODE     || 
       req_head->cmd_code == DATA_RESP_CODE ||
       req_head->cmd_code == DATA_CODE      || 
       req_head->cmd_code == CMD_RESP_CODE) {
        if(req_head->length>0)
        {
            if( (req_head->length+recv_len) > 0x800000 ) {
                FWLOG_WARN("common_buffer is not enough!!!");
            }
            *vaild_len = req_head->length;
        }
    }
    else
    {
        //procMessage
    }
    return 1;
}

void Request_ProcMessage(char * msg, int map_entry_id, int ori_dev_id)
{
    // Request *request = (Request *)msg;

    // printf("###########################\r\n \
    //     cmd: 0x%x len: 0x%x count: 0x%x index: 0x%x crc: 0x%x ori: 0x%x des: 0x%x \r\n data: ",\
    //     request->cmd_code,request->length,request->count,request->index,request->crc,request->ori_index,request->des_index);    
    // for(int i = 0; i < request->length; i ++)
    // {
    //     printf("%x ",*(unsigned char*)(msg++i));
    // }
    // printf("\r\n###########################\r\n");

    
    return ;
}

int Request_vaild_proc(char * msg, int recv_len, PortConfig cfg)
{
    FWLOG_INFO("Request_vaild_proc !!!");

    Request *req_head = (Request *)msg;
    switch(req_head->cmd_code)
    {
        case CMD_CODE:
            if(req_head->des_index == MINE_INDEX){
                FWLOG_INFO("cmd give me !!!");
                cfg.net_server->ProcMessage(msg, cfg.map_entry_id, cfg.dev_id, req_head->index, req_head->length, MESSAGE_HEAD_SIZE);
            }else{
                FWLOG_INFO("cmd net trans !!!");
                cfg.net_server->Trans_msg(msg, cfg.port_id, CMD_INDEX);
            }  
            FWLOG_INFO("服务器收到cmd数据: %s (端口 %s:%d) len: %d", msg, cfg.bind_ip, cfg.port, recv_len);
            break;
        case EVENT_CODE:
            FWLOG_INFO("服务器收到evnet数据: %s (端口 %s:%d) len: %d", msg+MESSAGE_HEAD_SIZE, cfg.bind_ip, cfg.port, recv_len);
            if(cfg.exception == nullptr)
            {
                FWLOG_INFO("(端口 %s:%d)服务器事件实例为空!!! ", cfg.bind_ip, cfg.port);
            }
            else
            {
                cfg.exception->EventMsg_tran(msg, cfg.port_id);
            }
            break;
        case DATA_RESP_CODE:
        case DATA_CODE:
            FWLOG_INFO("服务器收到data数据: %s (端口 %s:%d) len: %d", msg+MESSAGE_HEAD_SIZE, cfg.bind_ip, cfg.port, recv_len);
            cfg.net_server->Trans_msg(msg, cfg.port_id, DATA_INDEX);
            break;
        case CMD_RESP_CODE:
            FWLOG_INFO("服务器收到cmd_resp数据: %s (端口 %s:%d) len: %d", msg+MESSAGE_HEAD_SIZE, cfg.bind_ip, cfg.port, recv_len);
            cfg.net_server->Trans_msg(msg, cfg.port_id, CMD_INDEX);
            break;
        default:
            break;
    }

    return 1;
}
#endif

/////////////////////////////////////////////////////////////POS
int POS_head_proc(char * msg_head, int recv_len, int * vaild_len)
{
    FWLOG_INFO("POS_head_proc !!!");

    Head_frame * req_head = (Head_frame *)msg_head;
    req_head->head = ntohs(req_head->head);

    req_head->MessageType = ntohs(req_head->MessageType);
    req_head->MessageLen = ntohs(req_head->MessageLen);
    if(req_head->head == GNSS_HEAD) {
        if(req_head->MessageLen>0)
        {
            if( (req_head->MessageLen+recv_len) > 0x800000 ) {
                FWLOG_WARN("common_buffer is not enough!!!");
            }
            *vaild_len = req_head->MessageLen;
        }
    }
    else
    {
        //procMessage
    }
    return 1;
}

int POS_vaild_proc(char * msg, int recv_len, PortConfig cfg)
{
    FWLOG_INFO("POS_vaild_proc !!!");

    Head_frame * req_head = (Head_frame *)msg;
    req_head->head = ntohs(req_head->head);
    FWLOG_INFO("---POS_vaild_proc,head: 0x%lx...", *(uint64_t *)msg);

    switch(req_head->head)
    {
        case GNSS_HEAD:
            POS_ProcMessage(msg, cfg.map_entry_id, cfg.dev_id);
            FWLOG_INFO("服务器收到pos数据: %s (端口 %s:%d) len: %d", msg, cfg.bind_ip, cfg.port, recv_len);
            break;
        default:
            break;
    }

    return 1;
}

void POS_ProcMessage(char * msg, int map_entry_id, int ori_dev_id)
{
    Head_frame *request = (Head_frame *)msg;
    
    FWLOG_INFO("###########################\r\n head: 0x%x MessageType: 0x%x MessageLen: 0x%x \r\n data: ",\
        request->head,request->MessageType,request->MessageLen);    
    for(int i = 0; i < request->MessageLen; i ++)
    {
        printf("%x ",*(unsigned char*)(msg+GNSS_HEAD_LEN+i));
    }
    FWLOG_INFO("###########################");

    switch(request->MessageType)
    {
        case GNSS_frame_CMD:
            FWLOG_INFO("服务器收到GNSS_frame数据...");
            POS_GNSS_Print(msg+6);
            break;
        case WS_frame_CMD:
            FWLOG_INFO("服务器收到WS_frame数据...");
            POS_WS_Print(msg+6);
            break;
        case Gnss_MSG_frame_CMD:
            FWLOG_INFO("服务器收到Gnss_MSG_frame数据...");
            POS_Gnss_MSG_Print(msg+6);
            break;
        case Imu_MSG_frame_CMD:
            FWLOG_INFO("服务器收到Imu_MSG_frame数据...");
            POS_Imu_MSG_Print(msg+6);
            break;
        case Ws_MSG_frame_CMD:
            FWLOG_INFO("服务器收到Ws_MSG_frame数据...");
            POS_Ws_MSG_Print(msg+6);
            break;
        case Pos_MSG_frame_CMD:
            FWLOG_INFO("服务器收到Pos_MSG_frame数据...");
            POS_Pos_MSG_Print(msg+6);
        default:
            break;
    }
    return ;
}

void POS_GNSS_Print(char * msg)
{
    FWLOG_INFO("---POS_GNSS_Print...");
    //1 500 5 2
    GNSS_frame GNSS_frame_data;
    // GNSS_frame_data.DataLen = *(unsigned char*)msg;
    // memcpy(GNSS_frame_data.pBuffer, msg+1, DataLen);
    // memcpy(GNSS_frame_data.ReserveArr, msg+501, sizeof(ReserveArr));
    // GNSS_frame_data.crc = ntohs(*(unsigned short*)(msg+506));


    FWLOG_INFO("...");
    return;
}

void POS_WS_Print(char * msg)
{
    FWLOG_INFO("---POS_WS_Print...");
    //2 | 1 1 1 1 | 2 2 | 4 4 4 4 | 1 5 2
    WS_frame WS_frame_data;
    // WS_frame_data.Year = ntohs(*(unsigned short*)(msg));
    // GNSS_frame_data.Mon = (*(unsigned char*)(msg+2));
    // GNSS_frame_data.Day = (*(unsigned char*)(msg+2+1));
    // GNSS_frame_data.Hour = (*(unsigned char*)(msg+2+1+1));
    // GNSS_frame_data.Min = (*(unsigned char*)(msg+2+1+1+1));

    // GNSS_frame_data.Ms = ntohs(*(unsigned short*)(msg+2+1+1+1+1));
    // GNSS_frame_data.Reserve = ntohs(*(unsigned short*)(msg+2+1+1+1+1+2));
    // GNSS_frame_data.RLEnSpeed = ntohl(*(unsigned int*)(msg+2+1+1+1+1+2+2));
    // GNSS_frame_data.RREnSpeed = ntohl(*(unsigned int*)(msg+2+1+1+1+1+2+2+4));
    // GNSS_frame_data.FLEnSpeed = ntohl(*(unsigned int*)(msg+2+1+1+1+1+2+2+4+4));
    // GNSS_frame_data.FREnSpeed = ntohl(*(unsigned int*)(msg+2+1+1+1+1+2+2+4+4+4));
    // GNSS_frame_data.Flag = (*(unsigned char*)(msg+2+1+1+1+1+2+2+4+4+4+4));
    
    // memcpy(GNSS_frame_data.ReserveArr, msg+2+1+1+1+1+2+2+4+4+4+4+1, sizeof(ReserveArr));

    // GNSS_frame_data.crc = ntohs(*(unsigned short*)(msg+2+1+1+1+1+2+2+4+4+4+4+1+5));

    printf("...\r\n");
    return;
}

void POS_Gnss_MSG_Print(char * msg)
{
    FWLOG_INFO("---POS_Gnss_MSG_Print...");
    //2 4 4 | 8 8 8 8 | 8 4 4 6 2
    Gnss_MSG_frame Gnss_MSG_frame_data;

    // Gnss_MSG_frame_data.Reserve1 = ntohs(*(unsigned short*)(msg));

    // Gnss_MSG_frame_data.Week = ntohl(*(unsigned int*)(msg+2));
    // Gnss_MSG_frame_data.Reserve2 = ntohl(*(unsigned int*)(msg+2+4));

    // Gnss_MSG_frame_data.WeekSecond = ntohll(*(uint64_t*)(msg+2+4+4));
    // Gnss_MSG_frame_data.BLH = ntohll(*(uint64_t*)(msg+2+4+4+8));
    // Gnss_MSG_frame_data.DeltaENH = ntohll(*(uint64_t*)(msg+2+4+4+8+8));
    // Gnss_MSG_frame_data.VENH = ntohll(*(uint64_t*)(msg+2+4+4+8+8+8));
    // Gnss_MSG_frame_data.DeltaVENH = ntohll(*(uint64_t*)(msg+2+4+4+8+8+8+8));
   
    // Gnss_MSG_frame_data.Reserve2 = ntohl(*(unsigned int*)(msg+2+4+4+8+8+8+8+8));
    // Gnss_MSG_frame_data.Type = ntohl(*(unsigned int*)(msg+2+4+4+8+8+8+8+8+4));
    // memcpy(Gnss_MSG_frame_data.ReserveArr,msg+2+4+4+8+8+8+8+8+4+4,sizeof(ReserveArr));
    // Gnss_MSG_frame_data.crc = ntohs(*(unsigned short*)(msg+2+4+4+8+8+8+8+8+4+4+6));
    
    FWLOG_INFO("...");
    return;
}

void POS_Imu_MSG_Print(char * msg)
{
    FWLOG_INFO("---POS_Imu_MSG_Print...");
    //2 4 4 | 8 8 8 8 | 8 8 8 6 2
    Imu_MSG_frame Imu_MSG_frame_data;

    Imu_MSG_frame_data.Reserve1 = ntohs(*(unsigned short*)(msg));

    Imu_MSG_frame_data.Week = ntohl(*(unsigned int*)(msg+2));
    Imu_MSG_frame_data.Reserve2 = ntohl(*(unsigned int*)(msg+2+4));

    Imu_MSG_frame_data.WeekSecond = ntohll(*(uint64_t*)(msg+2+4+4));
    FWLOG_INFO("...Reserve1: [0x%x] Week: [0x%x] Reserve2: [0x%x] WeekSecond: [0x%lx]",\
            Imu_MSG_frame_data.Reserve1, Imu_MSG_frame_data.Week, Imu_MSG_frame_data.Reserve2, Imu_MSG_frame_data.WeekSecond);

    // Imu_MSG_frame_data.GyroX = ntohll(*(uint64_t*)(msg+2+4+4+8));
    // Imu_MSG_frame_data.GyroY = ntohll(*(uint64_t*)(msg+2+4+4+8+8));
    // Imu_MSG_frame_data.GyroZ = ntohll(*(uint64_t*)(msg+2+4+4+8+8+8));
    // Imu_MSG_frame_data.AccX = ntohll(*(uint64_t*)(msg+2+4+4+8+8+8+8));
    // Imu_MSG_frame_data.AccY = ntohl(*(uint64_t*)(msg+2+4+4+8+8+8+8+8));
    // Imu_MSG_frame_data.AccZ = ntohl(*(uint64_t*)(msg+2+4+4+8+8+8+8+8+8));
    
    // memcpy(Imu_MSG_frame_data.ReserveArr,msg+2+4+4+8+8+8+8+8+8+8,sizeof(ReserveArr));
    // Imu_MSG_frame_data.crc = ntohs(*(unsigned short*)(msg+2+4+4+8+8+8+8+8+8+8+6));
    
    FWLOG_INFO("...");
    return;
}

void POS_Ws_MSG_Print(char * msg)
{
    FWLOG_INFO("---POS_Ws_MSG_Print...");
    //2 4 4 | 8 8 8 8 | 8 1 5 2
    Ws_MSG_frame Ws_MSG_frame_data;

    // Ws_MSG_frame_data.Reserve1 = ntohs(*(unsigned short*)(msg));
    // Ws_MSG_frame_data.Week = ntohl(*(unsigned int*)(msg+2));
    // Ws_MSG_frame_data.Reserve2 = ntohl(*(unsigned int*)(msg+2+4));

    // Ws_MSG_frame_data.WeekSecond = ntohll(*(uint64_t*)(msg+2+4+4));
    // Ws_MSG_frame_data.RLVelocity = ntohll(*(uint64_t*)(msg+2+4+4+8));
    // Ws_MSG_frame_data.RRVelocity = ntohll(*(uint64_t*)(msg+2+4+4+8+8));
    // Ws_MSG_frame_data.FLVelocity = ntohll(*(uint64_t*)(msg+2+4+4+8+8+8));
    // Ws_MSG_frame_data.FRVelocity = ntohll(*(uint64_t*)(msg+2+4+4+8+8+8+8));
    // Ws_MSG_frame_data.Flag = ntohl(*(unsigned char*)(msg+2+4+4+8+8+8+8+8));

    // memcpy(Ws_MSG_frame_data.ReserveArr,msg+2+4+4+8+8+8+8+8+1,sizeof(ReserveArr));
    // Ws_MSG_frame_data.crc = ntohs(*(unsigned short*)(msg+2+4+4+8+8+8+8+8+1+5));
    
    FWLOG_INFO("...");
    return;
}

void POS_Pos_MSG_Print(char * msg)
{
    FWLOG_INFO("---POS_Pos_MSG_Print...");
    //2 4 4 8 4 4 | 8 8 8 8 | 8 8 8 8 | 1 1 1 13 2
    Pos_MSG_frame Pos_MSG_frame_data;

    // Pos_MSG_frame_data.Reserve1 = ntohs(*(unsigned short*)(msg));
    // Pos_MSG_frame_data.Week = ntohl(*(unsigned int*)(msg+2));
    // Pos_MSG_frame_data.Reserve2 = ntohl(*(unsigned int*)(msg+2+4));

    // Pos_MSG_frame_data.WeekSecond = ntohll(*(uint64_t*)(msg+2+4+4));
    // Pos_MSG_frame_data.Type = ntohl(*(unsigned int*)(msg+2+4+4+8));
    // Pos_MSG_frame_data.Reserve3 = ntohl(*(unsigned int*)(msg+2+4+4+8+4));
    // Pos_MSG_frame_data.Longitude = ntohll(*(uint64_t*)(msg+2+4+4+8+4+4));

    // Pos_MSG_frame_data.Latitude = ntohll(*(uint64_t*)(msg+2+4+4+8+4+4+8));
    // Pos_MSG_frame_data.Height = ntohll(*(uint64_t*)(msg+2+4+4+8+4+4+8+8));
    // Pos_MSG_frame_data.DeltaENH = ntohll(*(uint64_t*)(msg+2+4+4+8+4+4+8+8+8));
    // Pos_MSG_frame_data.Pitch = ntohll(*(uint64_t*)(msg+2+4+4+8+4+4+8+8+8+8));

    // Pos_MSG_frame_data.Roll = ntohll(*(uint64_t*)(msg+2+4+4+8+4+4+8+8+8+8+8));
    // Pos_MSG_frame_data.Yaw = ntohll(*(uint64_t*)(msg+2+4+4+8+4+4+8+8+8+8+8+8));
    // Pos_MSG_frame_data.DeltaPRY = ntohll(*(uint64_t*)(msg+2+4+4+8+4+4+8+8+8+8+8+8+8));
    // Pos_MSG_frame_data.NSV1 = (*(unsigned char*)(msg+2+4+4+8+4+4+8+8+8+8+8+8+8+8));

    // Pos_MSG_frame_data.NSV2 = (*(unsigned char*)(msg+2+4+4+8+4+4+8+8+8+8+8+8+8+8+1));
    // Pos_MSG_frame_data.GnssState = (*(unsigned char*)(msg+2+4+4+8+4+4+8+8+8+8+8+8+8+8+1+1));
   
    // memcpy(Pos_MSG_frame_data.ReserveArr,(msg+2+4+4+8+4+4+8+8+8+8+8+8+8+8+1+1+1),sizeof(ReserveArr));
    // Pos_MSG_frame_data.crc = ntohs(*(unsigned short*)(msg+2+4+4+8+4+4+8+8+8+8+8+8+8+8+1+1+1+13));

    
    FWLOG_INFO("...");
    return;
}

int Request_AI_head_proc(char *msg, int recv_len, int *vaild_len){
    if (!msg || !vaild_len) {
        return -1;
    }

    // 只要求收到“头结构”这么多字节即可
    if (recv_len < (int)sizeof(Request_508_proc)) {
        // 头还不够长，让上层继续 recv
        return 0;
    }

    // 不要直接改 msg，用一个临时变量接出来再 ntohs
    Request_508_proc head_net;
    memcpy(&head_net, msg, sizeof(head_net));
 
    uint16_t cmd_code = head_net.cmd_code;
    uint16_t count    = head_net.count;
    uint8_t  length   = head_net.length;
    uint8_t  dev_id   = head_net.dev_id;
    uint16_t index    = head_net.index;

    // 检查帧头是否为 EB90
    if (cmd_code != 0xEB90) {
        if(cmd_code != 0xEBA0){
            FWLOG_ERROR("Request_AI_head_proc: invalid cmd_code=0x%04X", cmd_code);
            return -1;
        }
    }

 
    *vaild_len = (int)length + 2 - recv_len;   // “除帧头外的所有字段长度”
    return *vaild_len;         // 返回值也用 length，供 tcp_xxx_thread 当 body 长度用
}


int Request_AI_vaild_proc(char *msg, int recv_len, PortConfig cfg){
    int ret = -1;
    if (!msg || recv_len <= 0) {
        return -1;
    }

    if (recv_len < 1 + 2 + 1) {
        FWLOG_ERROR("UART valid proc: len too short: %d", recv_len);  
        return -1;
    }
    uint8_t len = static_cast<uint8_t>(msg[4]);
    uint8_t dev_id = static_cast<uint8_t>(msg[5]);
    uint16_t cmd_id = (static_cast<uint8_t>(msg[6]) << 8) |
                      static_cast<uint8_t>(msg[7]);

    int payload_len = recv_len - 9;   //dev_id + cmd_id + crc
    uint8_t *payload = reinterpret_cast<uint8_t*>(msg + 8);
    uint8_t recv_crc = static_cast<uint8_t>(msg[recv_len - 1]);


    FWLOG_INFO("UART valid: dev_id=%u cmd_id=0x%04X payload_len=%d (port %s:%d)",
           dev_id, cmd_id, payload_len, cfg.bind_ip, cfg.port);
    
    switch(cmd_id){ 
        case CMD_FPGA:

            break;

        case CMD_AI:

            break;
        
        case CMD_AI_START_DETECT:
            tcp_send_all(cfg.conn.fd,msg,recv_len);
            break;
        
        case CMD_AI_IMAGE_TRANS:
            tcp_send_all(cfg.conn.fd,msg,recv_len);
            break;

        case CMD_AI_STATUS_GET:
            tcp_send_all(cfg.conn.fd,msg,recv_len);

            break;

        default:

            break;
    }
    return 1;
    
}

int Request_User_head_proc(char *msg, int recv_len, int *vaild_len)
{
    if (!msg || !vaild_len) {
        return -1;
    }

    // 只要求收到“头结构”这么多字节即可
    if (recv_len < (int)sizeof(Request_508_proc)) {
        // 头还不够长，让上层继续 recv
        return 0;
    }

    // 不要直接改 msg，用一个临时变量接出来再 ntohs
    Request_508_proc head_net;
    memcpy(&head_net, msg, sizeof(head_net));
 
    uint16_t cmd_code = ntohs(head_net.cmd_code);
    uint16_t count    = ntohs(head_net.count);
    uint8_t  length   = head_net.length;
    uint8_t  dev_id   = head_net.dev_id;
    uint16_t index    = ntohs(head_net.index);

    // 检查帧头是否为 EB90
    if (cmd_code != 0xEB90) {
        FWLOG_ERROR("Request_User_head_proc: invalid cmd_code=0x%04X", cmd_code);
        return -1;
    }

 
    *vaild_len = (int)length + 2 - recv_len;   // “除帧头外的所有字段长度”
    return *vaild_len;         // 返回值也用 length，供 tcp_xxx_thread 当 body 长度用
}

int Request_User_vaild_proc(char *msg, int recv_len, PortConfig cfg){
      // total_len = HEAD_LEN + remain = 8 + (length - 6) = length + 2(EB90)
    if (!msg || recv_len <= (int)sizeof(Request_508_proc)) {
        return -1;
    }

    Request_508_proc head_net;
    memcpy(&head_net, msg, sizeof(head_net));

    uint16_t cmd_code = ntohs(head_net.cmd_code);
    uint16_t count    = ntohs(head_net.count);
    uint8_t  len_field= head_net.length;
    uint8_t  dev_id   = head_net.dev_id;
    uint16_t index    = ntohs(head_net.index);

    if (cmd_code != 0xEB90) {
        return -1;
    }

    
    if (recv_len != (int)(len_field + 2)) {
        FWLOG_INFO("len mismatch: total=%d len_field=%u", recv_len, len_field);
    }

    // ---- CRC: 从 offset=2 到 offset=total_len-2 累加，最后一字节是 CRC ----
    uint8_t calc_crc = 0;
    calc_crc = sum_crc((unsigned char *)(msg + 2), (int)(recv_len - 3));
    uint8_t recv_crc = (uint8_t)msg[recv_len - 1];

    if (calc_crc != recv_crc) {
        FWLOG_ERROR("crc error: calc=0x%02X recv=0x%02X", calc_crc, recv_crc);
        return -1;
    }

    // body 部分指针（从 dev_id 开始）
    int head_len = sizeof(Request_508_proc) -3;
    char *body   = msg + head_len;
    int  body_len= recv_len - head_len -1;

    if(dev_id == BURNT_1_FLAG || dev_id == BURNT_2_FLAG || dev_id == BURNT_3_FLAG){
        InterFace_Protocol::GetInstance()->Request_InterFace_vaild_proc(msg,recv_len,cfg);
    }else if(dev_id == MINE_INDEX){
        if (cfg.net_server && cfg.map_entry_id >= 0) {
            cfg.net_server->ProcMessage(msg,
                                        cfg.map_entry_id,
                                        dev_id,
                                        index,
                                        body_len,
                                        head_len);
        }
    }else{

        DeviceMsg out;
        out.payload.assign(
            (uint8_t*)msg,
            (uint8_t*)msg + recv_len
        );
        out.len = recv_len;
        DeviceMsgQueue::GetInstance()->push(dev_id, out);
        FWLOG_INFO("dev_id: %x; payload: %.*s",
          dev_id,
          (int)out.payload.size(),
          (const char*)out.payload.data());

    }


    return 0;
}