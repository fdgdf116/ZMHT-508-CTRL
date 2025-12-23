#include "Uart_protocol.h"
#include "util.h"
#include "fw_log.hpp"

#define CMD_NUM 2
const char *cmd[CMD_NUM] = {"sem 2", "set 100"};

void InterFace_Protocol::init(int baud_){

    baud = baud_;

    //给硬件串口号
    duart = new hardware::Duart(0,false);

    if(duart == NULL){
        FWLOG_ERROR("Uart init error");
        return ;
    }
    //初始化串口设备
    duart->Init(baud);
    FWLOG_INFO("Uart init ok");

}


void InterFace_Protocol::Request_InterFace_head_proc(char *msg,
                                                     int recv_len,
                                                     int* vaild_len)
{
    if (!msg || recv_len <= 0 || !vaild_len) {
        return;
    }

    if (recv_len < (int)sizeof(Request_InterFace_proc)) {
        FWLOG_ERROR("UART head too short, len=%d", recv_len);
        return;
    }

    auto *req = reinterpret_cast<Request_InterFace_proc*>(msg);

    Request_InterFace_proc hdr{};
    hdr.cmd_code = ntohs(req->cmd_code);
    hdr.count    = ntohs(req->count);
    hdr.length   = req->length;     // 1 字节，无需 ntohs
    hdr.dev_id   = req->dev_id;
    hdr.index   = ntohs(req->index);
    //hdr.crc      = req->crc;

    // CRC 计算范围视协议而定，常见是“除最后一个字节CRC外的所有字节”
    // uint8_t calc_crc = sum_crc(reinterpret_cast<uint8_t*>(msg + 2),
    //                            recv_len - 2);
    // if ((hdr.crc != calc_crc) || (hdr.cmd_code != 0xEB90)) {
    //     printf("crc or frame head error: calc=0x%02X recv=0x%02X cmd_code=0x%04X\n",
    //            calc_crc, hdr.crc, hdr.cmd_code);
    //     return;
    // }

    // 指令长度 = 从设备ID到校验和这一整段
    if (hdr.length == 0) {
        *vaild_len = 0;
    } else {
        *vaild_len = hdr.length;
    }

    // 记住头部给 vaild_proc 用
    last_hdr_ = hdr;
}



void InterFace_Protocol::Request_InterFace_vaild_proc(char *msg,
                                                      int recv_len,
                                                      PortConfig cfg)
{
    int ret = -1;
    if (!msg || recv_len <= 0) {
        return;
    }


    if (recv_len < 1 + 2 + 1) {
        FWLOG_ERROR("UART valid proc: len too short: %d", recv_len);  
        return;
    }

    uint8_t dev_id = static_cast<uint8_t>(msg[2]);
    uint16_t cmd_id = (static_cast<uint8_t>(msg[3]) << 8) |
                      static_cast<uint8_t>(msg[4]);

    int payload_len = recv_len - 7;   //dev_id + cmd_id + crc
    uint8_t *payload = reinterpret_cast<uint8_t*>(msg + 5);
    uint8_t recv_crc = static_cast<uint8_t>(msg[recv_len - 1]);


    FWLOG_INFO("UART valid: dev_id=%u cmd_id=0x%04X payload_len=%d",
           dev_id, cmd_id, payload_len);


    switch (cmd_id)
    {
    case CMD_START_PHOTO:
        {
            if(payload[0] == 0x01){
                //选择相机1
                Select_Photo(0);
                Uart_cmd_send();
                usleep(20 * 1000);
                Select_Photo(1);
                Uart_cmd_send();
                usleep(20 * 1000);
                Select_Photo(2);
                Uart_cmd_send();
            }else{

            }

            
            
        }
        break;

    case CMD_PHOTO_MODE_SELECT:
        {
            if (payload_len < 1) {
                FWLOG_ERROR("CMD_PHOTO_MODE_SELECT payload too short");
                break;
            }
            uint8_t mode = payload[0];
            FWLOG_INFO("CMD_PHOTO_MODE_SELECT mode=%u", mode);
            
        }
        break;

    case CMD_PHOTO_KB_CALIB_ENABLE:
        {
            if (payload_len < 1) {
                FWLOG_ERROR("CMD_PHOTO_KB_CALIB_ENABLE payload too short");
                break;
            }
            uint8_t enable = payload[0];
            FWLOG_INFO("CMD_PHOTO_KB_CALIB_ENABLE enable=%u", enable);

        }
        break;

    case CMD_PHOTO_TDI_CALIB_ENABLE:
        {
            // 按协议解析 payload
        }
        break;

    case CMD_PHOTO_CALIBE_ENABLE:
        {
        }
        break;

    case CMD_PHOTO_FRAME_EXT:
        {
        }
        break;

    case CMD_PHOTO_CHANNEL_SELECT:
        {
        }
        break;

    case CMD_PHOTO_TRIGGER_CYCLE_SELECT:
        {
        }
        break;

    case CMD_PHOTO_TRIGGER_CYCLE_FIXED:
        {
        }
        break;

    default:
        FWLOG_INFO("UART valid: unknown cmd_id=0x%04X dev_id=%u",
               cmd_id, dev_id);
        break;
    }
}

void InterFace_Protocol::Uart_cmd_send(){
    int ret = -1;
    char recv[16];
    for(int i=0;i<CMD_NUM;i++){
        ret = duart->WriteNoBlock(cmd[i],strlen(cmd[i]));
        if(ret < 0){
            FWLOG_ERROR("Uart Send : %d",ret);
            return ;
        }
        duart->ReadWithBlock(recv,sizeof(recv) - 1);
        if(strcmp(recv,"ok") != 0){
            FWLOG_ERROR("photo ACK error!");
            return ;
        }
    }
}

int InterFace_Protocol::Select_Photo(int index){
    int ret = -1;
    ret =  duart->Write_Reg(0x20,index);
    if(ret < 0){
        FWLOG_ERROR("Uart Send failed!");
        return -1;
    }
    return ret;
}


IMPLEMENT_SINGLETON(InterFace_Protocol)