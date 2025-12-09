#include "cmd_analysis.h"
#include "net_main.h" // 包含 NetServer 类的完整定义
#include "n_event.h" // 包含 NetEvent 类的完整定义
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
    tcp_log("Request_508_head_proc !!!");

    Request_508_proc * req_head = (Request_508_proc *)msg_head;
    req_head->cmd_code = ntohs(req_head->cmd_code);
    req_head->count = ntohs(req_head->count);
    req_head->length = ntohl(req_head->length);
    req_head->dev_id = (req_head->dev_id);
    req_head->reserve= (req_head->reserve);
    req_head->index = ntohs(req_head->index);
    printf("####head: 0x%x count: 0x%x length: 0x%x dev_id: 0x%x index: 0x%x reserve: 0x%x \r\n",\
            req_head->cmd_code, req_head->count, req_head->length, req_head->dev_id, req_head->index, req_head->reserve);
    if(req_head->cmd_code == CMD_508_CODE       || 
    //    req_head->cmd_code == EVENT_CODE     || 
    //    req_head->cmd_code == DATA_RESP_CODE ||
    //    req_head->cmd_code == DATA_CODE      || 
       req_head->cmd_code == EVENT_508_CODE) {
        if(req_head->length>0)
        {
            if( (req_head->length+recv_len) > 0x800000 ) {
                printf("common_buffer is not enough!!!\r\n");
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

    printf("###########################\r\n \
        cmd: 0x%x len: 0x%x count: 0x%x index: 0x%x dev_id: 0x%x index: 0x%x reserve: 0x%x \r\n data: ",\
        request->cmd_code,request->length,request->count,request->index,request->dev_id,request->index,request->reserve);    
    for(int i = 0; i < request->length; i ++)
    {
        printf("%x ",*(unsigned char*)(msg+PROC_508_HEAD_SIZE+i));
    }
    printf("\r\n###########################\r\n");
    return ;
}

int Request_508_vaild_proc(char * msg, int recv_len, PortConfig cfg)
{
    tcp_log("Request_508_vaild_proc !!!");
    Request_508_proc * req_head = (Request_508_proc *)msg;

    switch(req_head->cmd_code)
    {
        case CMD_508_CODE:
            if(req_head->dev_id == MINE_INDEX){
                if((req_head->index & 0xFF00) == 0x0200)
                {
                    tcp_log("cmd uart trans !!!");
                    cfg.net_server->Uart_Trans_msg(msg, 0, req_head->length+PROC_508_HEAD_SIZE);//注意字节序
                }
                else
                {
                    tcp_log("cmd give me !!!");
                    cfg.net_server->ProcMessage(msg, cfg.map_entry_id, cfg.dev_id, req_head->index, req_head->length, PROC_508_HEAD_SIZE);
                }
                // cfg.net_server->Request_508_ProcMessage(msg, cfg.map_entry_id, cfg.dev_id);
            }else{
                tcp_log("cmd net trans !!!");
                cfg.net_server->Net_Trans_msg(msg, req_head->dev_id, CMD_INDEX, req_head->length+PROC_508_HEAD_SIZE);
            }  
            tcp_log("服务器收到cmd数据: %s (端口 %s:%d) len: %d", msg, cfg.bind_ip, cfg.port, recv_len);
            break;
        case EVENT_508_CODE:
            tcp_log("服务器收到evnet数据: %s (端口 %s:%d) len: %d", msg+20, cfg.bind_ip, cfg.port, recv_len);
            if(cfg.exception == nullptr)
            {
                tcp_log("(端口 %s:%d)服务器事件实例为空!!! ", cfg.bind_ip, cfg.port);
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
    tcp_log("Request_head_proc !!!");

    Request * req_head = (Request *)msg_head;
    req_head->cmd_code = ntohl(req_head->cmd_code);
    req_head->length = ntohl(req_head->length);
    req_head->count = ntohs(req_head->count);
    req_head->index = ntohs(req_head->index);
    req_head->crc = ntohs(req_head->crc);
    req_head->ori_index = ntohs(req_head->ori_index);
    req_head->des_index= ntohs(req_head->des_index);
     printf("####head: 0x%x count: 0x%x length: 0x%x des_index: 0x%x index: 0x%x crc: 0x%x \r\n",\
            req_head->cmd_code, req_head->count, req_head->length, req_head->des_index, req_head->index, req_head->crc);

    if(req_head->cmd_code == CMD_CODE       || 
       req_head->cmd_code == EVENT_CODE     || 
       req_head->cmd_code == DATA_RESP_CODE ||
       req_head->cmd_code == DATA_CODE      || 
       req_head->cmd_code == CMD_RESP_CODE) {
        if(req_head->length>0)
        {
            if( (req_head->length+recv_len) > 0x800000 ) {
                printf("common_buffer is not enough!!!\r\n");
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
    //     printf("%x ",*(unsigned char*)(msg+MESSAGE_HEAD_SIZE+i));
    // }
    // printf("\r\n###########################\r\n");

    
    return ;
}

int Request_vaild_proc(char * msg, int recv_len, PortConfig cfg)
{
    tcp_log("Request_vaild_proc !!!");

    Request * req_head = (Request *)msg;
    switch(req_head->cmd_code)
    {
        case CMD_CODE:
            if(req_head->des_index == MINE_INDEX){
                tcp_log("cmd give me !!!");
                cfg.net_server->ProcMessage(msg, cfg.map_entry_id, cfg.dev_id, req_head->index, req_head->length, MESSAGE_HEAD_SIZE);
            }else{
                tcp_log("cmd net trans !!!");
                cfg.net_server->Trans_msg(msg, cfg.port_id, CMD_INDEX);
            }  
            tcp_log("服务器收到cmd数据: %s (端口 %s:%d) len: %d", msg, cfg.bind_ip, cfg.port, recv_len);
            break;
        case EVENT_CODE:
            tcp_log("服务器收到evnet数据: %s (端口 %s:%d) len: %d", msg+MESSAGE_HEAD_SIZE, cfg.bind_ip, cfg.port, recv_len);
            if(cfg.exception == nullptr)
            {
                tcp_log("(端口 %s:%d)服务器事件实例为空!!! ", cfg.bind_ip, cfg.port);
            }
            else
            {
                cfg.exception->EventMsg_tran(msg, cfg.port_id);
            }
            break;
        case DATA_RESP_CODE:
        case DATA_CODE:
            tcp_log("服务器收到data数据: %s (端口 %s:%d) len: %d", msg+MESSAGE_HEAD_SIZE, cfg.bind_ip, cfg.port, recv_len);
            cfg.net_server->Trans_msg(msg, cfg.port_id, DATA_INDEX);
            break;
        case CMD_RESP_CODE:
            tcp_log("服务器收到cmd_resp数据: %s (端口 %s:%d) len: %d", msg+MESSAGE_HEAD_SIZE, cfg.bind_ip, cfg.port, recv_len);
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
    tcp_log("POS_head_proc !!!");

    Head_frame * req_head = (Head_frame *)msg_head;
    req_head->head = ntohs(req_head->head);

    req_head->MessageType = ntohs(req_head->MessageType);
    req_head->MessageLen = ntohs(req_head->MessageLen);
    if(req_head->head == GNSS_HEAD) {
        if(req_head->MessageLen>0)
        {
            if( (req_head->MessageLen+recv_len) > 0x800000 ) {
                printf("common_buffer is not enough!!!\r\n");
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
    tcp_log("POS_vaild_proc !!!");

    Head_frame * req_head = (Head_frame *)msg;
    req_head->head = ntohs(req_head->head);
    printf("---POS_vaild_proc,head: 0x%lx...\r\n", *(uint64_t *)msg);

    switch(req_head->head)
    {
        case GNSS_HEAD:
            POS_ProcMessage(msg, cfg.map_entry_id, cfg.dev_id);
            tcp_log("服务器收到pos数据: %s (端口 %s:%d) len: %d", msg, cfg.bind_ip, cfg.port, recv_len);
            break;
        default:
            break;
    }

    return 1;
}

void POS_ProcMessage(char * msg, int map_entry_id, int ori_dev_id)
{
    Head_frame *request = (Head_frame *)msg;
    
    printf("###########################\r\n head: 0x%x MessageType: 0x%x MessageLen: 0x%x \r\n data: ",\
        request->head,request->MessageType,request->MessageLen);    
    for(int i = 0; i < request->MessageLen; i ++)
    {
        printf("%x ",*(unsigned char*)(msg+GNSS_HEAD_LEN+i));
    }
    printf("\r\n###########################\r\n");

    switch(request->MessageType)
    {
        case GNSS_frame_CMD:
            tcp_log("服务器收到GNSS_frame数据...\r\n");
            POS_GNSS_Print(msg+6);
            break;
        case WS_frame_CMD:
            tcp_log("服务器收到WS_frame数据...\r\n");
            POS_WS_Print(msg+6);
            break;
        case Gnss_MSG_frame_CMD:
            tcp_log("服务器收到Gnss_MSG_frame数据...\r\n");
            POS_Gnss_MSG_Print(msg+6);
            break;
        case Imu_MSG_frame_CMD:
            tcp_log("服务器收到Imu_MSG_frame数据...\r\n");
            POS_Imu_MSG_Print(msg+6);
            break;
        case Ws_MSG_frame_CMD:
            tcp_log("服务器收到Ws_MSG_frame数据...\r\n");
            POS_Ws_MSG_Print(msg+6);
            break;
        case Pos_MSG_frame_CMD:
            tcp_log("服务器收到Pos_MSG_frame数据...\r\n");
            POS_Pos_MSG_Print(msg+6);
        default:
            break;
    }
    return ;
}

void POS_GNSS_Print(char * msg)
{
    tcp_log("---POS_GNSS_Print...\r\n");
    //1 500 5 2
    GNSS_frame GNSS_frame_data;
    // GNSS_frame_data.DataLen = *(unsigned char*)msg;
    // memcpy(GNSS_frame_data.pBuffer, msg+1, DataLen);
    // memcpy(GNSS_frame_data.ReserveArr, msg+501, sizeof(ReserveArr));
    // GNSS_frame_data.crc = ntohs(*(unsigned short*)(msg+506));


    printf("...\r\n");
    return;
}

void POS_WS_Print(char * msg)
{
    tcp_log("---POS_WS_Print...\r\n");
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
    tcp_log("---POS_Gnss_MSG_Print...\r\n");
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
    
    printf("...\r\n");
    return;
}

void POS_Imu_MSG_Print(char * msg)
{
    tcp_log("---POS_Imu_MSG_Print...\r\n");
    //2 4 4 | 8 8 8 8 | 8 8 8 6 2
    Imu_MSG_frame Imu_MSG_frame_data;

    Imu_MSG_frame_data.Reserve1 = ntohs(*(unsigned short*)(msg));

    Imu_MSG_frame_data.Week = ntohl(*(unsigned int*)(msg+2));
    Imu_MSG_frame_data.Reserve2 = ntohl(*(unsigned int*)(msg+2+4));

    Imu_MSG_frame_data.WeekSecond = ntohll(*(uint64_t*)(msg+2+4+4));
    printf("...Reserve1: [0x%x] Week: [0x%x] Reserve2: [0x%x] WeekSecond: [0x%lx] \r\n",\
            Imu_MSG_frame_data.Reserve1, Imu_MSG_frame_data.Week, Imu_MSG_frame_data.Reserve2, Imu_MSG_frame_data.WeekSecond);

    // Imu_MSG_frame_data.GyroX = ntohll(*(uint64_t*)(msg+2+4+4+8));
    // Imu_MSG_frame_data.GyroY = ntohll(*(uint64_t*)(msg+2+4+4+8+8));
    // Imu_MSG_frame_data.GyroZ = ntohll(*(uint64_t*)(msg+2+4+4+8+8+8));
    // Imu_MSG_frame_data.AccX = ntohll(*(uint64_t*)(msg+2+4+4+8+8+8+8));
    // Imu_MSG_frame_data.AccY = ntohl(*(uint64_t*)(msg+2+4+4+8+8+8+8+8));
    // Imu_MSG_frame_data.AccZ = ntohl(*(uint64_t*)(msg+2+4+4+8+8+8+8+8+8));
    
    // memcpy(Imu_MSG_frame_data.ReserveArr,msg+2+4+4+8+8+8+8+8+8+8,sizeof(ReserveArr));
    // Imu_MSG_frame_data.crc = ntohs(*(unsigned short*)(msg+2+4+4+8+8+8+8+8+8+8+6));
    
    printf("...\r\n");
    return;
}

void POS_Ws_MSG_Print(char * msg)
{
    tcp_log("---POS_Ws_MSG_Print...\r\n");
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
    
    printf("...\r\n");
    return;
}

void POS_Pos_MSG_Print(char * msg)
{
    tcp_log("---POS_Pos_MSG_Print...\r\n");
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

    
    printf("...\r\n");
    return;
}