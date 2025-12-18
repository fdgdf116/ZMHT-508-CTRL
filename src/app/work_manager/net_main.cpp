#include "net_main.h"
#include <functional>
#include <iostream>
#include <cstring>
#include <fstream>
#include "net_tcp_n.h"
#include "h_fpga.h"
#include "fw_log.hpp"
#include "Uart_protocol.h"

extern "C"{
}
namespace network {

#if DEBUG_ENTIRE

NetServer::AnswerMapEntry NetServer::map_entry_[] = 
{
        //电台控制命令 
        /* 1.系统操作 */
        { (short)0x0102, &NetServer::UpdataTime },
        { (short)0x0103, &NetServer::SystemReboot },
        { (short)0x0104, &NetServer::Get_Device_Work_State },

		/* 2.NVME相关命令 */
        { (short)0x0200, &NetServer::Write_Nvme_Control  },
        { (short)0x0201, &NetServer::Read_Nvme_Control },
        { (short)0x0202, &NetServer::Preview_Channel_Select },
        { (short)0x0203, &NetServer::Preview_Contol },
        { (short)0x0204, &NetServer::Preview_File },
        { (short)0x0205, &NetServer::Net_Download_File_Path  },
        { (short)0x0206, &NetServer::Net_Download_File  },
    	{ (short)0x0207, &NetServer::Read_To_FPGA_Nvme_Control },
    
        /* 3.文件操作相关命令 */
        { (short)0x0300, &NetServer::CreateFileOrDir },
        { (short)0x0301, &NetServer::DeleteFileOrDir },
        { (short)0x0302, &NetServer::RenameFileOrDir },
        { (short)0x0303, &NetServer::UploadFileList  },
        { (short)0x0304, &NetServer::Format_NVME  },
        { (short)0x0305, &NetServer::Set_File_Name_Ruler  },

        /* 4.寄存器相关命令 */
        { (short)0x0400, &NetServer::WriteFpgaRegister },
    	{ (short)0x0401, &NetServer::ReadFpgaRegister  },

	    { (short)0, NULL },
    };
#else



HeadProtocol NetServer::head_proc_[PTOTOCOL_NUM] = 
{
    {PROC_508_HEAD_SIZE, &Request_AI_head_proc, &Request_AI_vaild_proc},
    {PROC_508_HEAD_SIZE, nullptr, nullptr},
    {PROC_508_HEAD_SIZE, &Request_User_head_proc, &Request_User_vaild_proc}
    // {PROC_508_HEAD_SIZE,    &Request_508_head_proc,  &Request_508_vaild_proc},
    // {MESSAGE_HEAD_SIZE,     &Request_head_proc,      &Request_vaild_proc},
    // {GNSS_HEAD_LEN,         &POS_head_proc,          &POS_vaild_proc}
};

std::map<short, NetServer::NAnswerMapEntry> NetServer::map_entry_[MAP_ENTRY_NUM] = {
    {
        //AI板
        { (short)0x0200, {"Cmd_ai_t",  nullptr, nullptr}},
        { (short)0x0300, {"Cmd_ai_t",  nullptr, nullptr}},
        { (short)0x0400, {"Cmd_ai_t",  nullptr, nullptr}},
        { (short)0xffff, {nullptr, nullptr, nullptr}}
    },

    {  
        //存储板
        { (short)0x0200, {"Cmd_ctl_t", nullptr,  &NetServer::Printf_request_test_ai}},
        { (short)0xffff, {nullptr, nullptr, nullptr}}
    },

    {
        { (short)0x0000, {"Cmd_Master_Ctl_t", nullptr, &NetServer::master_508_ctrl_power} },
        { (short)0x0001, {"Cmd_Master_Ctl_t", nullptr, &NetServer::master_508_ctrl_power} },
        { (short)0x0002, {"Cmd_Master_Ctl_t", nullptr, &NetServer::master_508_ctrl_power} },
        { (short)0x0003, {"Cmd_Master_Ctl_t", nullptr, &NetServer::master_508_ctrl_power} },
        { (short)0x0004, {"Cmd_Master_Ctl_t", nullptr, &NetServer::master_508_ctrl_power} },
        { (short)0x0005, {"Cmd_Master_Ctl_t", nullptr, &NetServer::master_508_ctrl_power} },
        { (short)0x0100, {"Cmd_Master_Ctl_t", nullptr, &NetServer::Printf_request_508_ctrl_board_power} }, //压缩下传
        { (short)0x0200, {"Cmd_Master_Ctl_t", nullptr, &NetServer::master_508_ctrl_camera} }, //相机控制
        { (short)0x0201, {"Cmd_Master_Ctl_t", nullptr, &NetServer::master_508_ctrl_camera} },
        { (short)0x0202, {"Cmd_Master_Ctl_t", nullptr, &NetServer::master_508_ctrl_camera} },
        { (short)0x0203, {"Cmd_Master_Ctl_t", nullptr, &NetServer::master_508_ctrl_camera} },
        { (short)0x0204, {"Cmd_Master_Ctl_t", nullptr, &NetServer::master_508_ctrl_camera} },
        { (short)0x0205, {"Cmd_Master_Ctl_t", nullptr, &NetServer::master_508_ctrl_camera} },
        { (short)0x0206, {"Cmd_Master_Ctl_t", nullptr, &NetServer::master_508_ctrl_camera} },
        { (short)0x0207, {"Cmd_Master_Ctl_t", nullptr, &NetServer::master_508_ctrl_camera} },
        { (short)0x1111, {"Cmd_Master_Ctl_t", nullptr, &NetServer::master_508_ctrl_telemetry} },
        { (short)0xffff, {nullptr, nullptr, nullptr}}
    }
};


// NetServer::NAnswerMapEntry NetServer::ctl_map_entry_b[] = 
// {//AI板控制命令 
//     { (unsigned short)0x0000,   &NetServer::ctl_t, &NetServer::Printf_request_test_ctl},//0表示全部相机断电，FF表示全部相机加电
//     { (unsigned short)0x0001,   &NetServer::ctl_t, &NetServer::Printf_request_test_ctl},//00焦面接口板1下电，FF焦面接口板1上电
//     { (unsigned short)0x0002,   &NetServer::ctl_t, &NetServer::Printf_request_test_ctl},//00焦面接口板2下电，FF焦面接口板2上电
//     { (unsigned short)0x0003,   &NetServer::ctl_t, &NetServer::Printf_request_test_ctl},//00焦面接口板3下电，FF焦面接口板3上电
//     { (unsigned short)0x0004,   &NetServer::ctl_t, &NetServer::Printf_request_test_ctl},//00存储板下电，FF存储板上电
//     { (unsigned short)0x0005,   &NetServer::ctl_t, &NetServer::Printf_request_test_ctl},//00 AI板下电，FF AI板上电
//     { (unsigned short)0x0100,   &NetServer::ctl_t, &NetServer::Printf_request_test_ctl},//1表示开启压缩下传

//     { (unsigned short)0x0200,   &NetServer::ctl_t, &NetServer::Camera_Ctrl}, //相机1, 通过串口转发
//     { (unsigned short)0x0201,   &NetServer::ctl_t, &NetServer::Camera_Ctrl}, //相机2, 通过串口转发
//     { (unsigned short)0x0202,   &NetServer::ctl_t, &NetServer::Camera_Ctrl}, //相机3, 通过串口转发
//     { (unsigned short)0x0203,   &NetServer::ctl_t, &NetServer::Camera_Ctrl}, //相机4, 通过串口转发
//     { (unsigned short)0x0204,   &NetServer::ctl_t, &NetServer::Camera_Ctrl}, //相机5, 通过串口转发
//     { (unsigned short)0x0205,   &NetServer::ctl_t, &NetServer::Camera_Ctrl}, //相机6, 通过串口转发
//     { (unsigned short)0x0206,   &NetServer::ctl_t, &NetServer::Camera_Ctrl}, //相机7, 通过串口转发
//     { (unsigned short)0x0207,   &NetServer::ctl_t, &NetServer::Camera_Ctrl}, //相机8, 通过串口转发

//     { (unsigned short)0x0004,   &NetServer::ctl_t, &NetServer::Printf_request_test_ctl},
//     { (unsigned short)0x0004,   &NetServer::ctl_t, &NetServer::Printf_request_test_ctl},

//     { (unsigned short)0, nullptr, nullptr},

// };

void NetServer::Initialize_Instances()
{
    // 当前对象要用的那一组 map
    auto &current_map = map_entry_[map_entry_id_];

    switch (map_entry_id_) {
    case AI_INDEX: {
        for (auto &kv : current_map) {
            NAnswerMapEntry &entry = kv.second;
            if (entry.protocol_name &&
                std::strcmp(entry.protocol_name, "Cmd_ai_t") == 0) {
                entry.protocol_instance = &ai_t_;      // ai_t_ 是 NetServer 的成员
            }
        }
        break;
    }

    case SAVE_INDEX: {
        for (auto &kv : current_map) {
            NAnswerMapEntry &entry = kv.second;
            if (entry.protocol_name &&
                std::strcmp(entry.protocol_name, "Cmd_ctl_t") == 0) {
                entry.protocol_instance = &ctl_t_;
            }
        }
        break;
    }

    case USER_INDEX: {
        for (auto &kv : current_map) {
            NAnswerMapEntry &entry = kv.second;
            if (entry.protocol_name &&
                std::strcmp(entry.protocol_name, "Cmd_Master_Ctl_t") == 0) {
                entry.protocol_instance = &Cmd_Master_Ctl_t_;
            }
        }
        break;
    }

    default:
        break;
    }
}



#endif

NetServer::NetServer() {  
    down_channel_ = -1;
}
void handle_pipe(int sig) {
    //不做任何处理即可
}

int NetServer::Init(int map_entry_id) {  
    struct sigaction action;
    action.sa_handler = &handle_pipe;
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0;
    sigaction(SIGPIPE, &action, NULL);
     /* init server */
    map_entry_id_ = map_entry_id;
    Initialize_Instances();

#if DEBUG_TCP_MODE
    // if (tcp_manager_init(&tcp_socket_manager_, TCP_CONFIG_PATH, this, GNSS_HEAD_LEN, POS_head_proc, POS_vaild_proc) != 0) {
    if (tcp_manager_init(&tcp_socket_manager_, TCP_CONFIG_PATH, this, map_entry_id_ ,head_proc_[map_entry_id_]) != 0) {
    // if (tcp_manager_init(&tcp_socket_manager_, TCP_CONFIG_PATH, this, MESSAGE_HEAD_SIZE, Request_head_proc, Request_vaild_proc) != 0) {
        tcp_log("TCP管理器初始化失败");////#####
        return 1;
    }
    printf("已加载 %d 个端口配置:\n", tcp_socket_manager_.config_count);


#else
    if(server_) return 0;
    server_ = new TcpSocket;
    int ret = server_->CreateServer(CMD_PORT);
    if ( ret ) {
        log("1.create cmd server socket fail %d", ret);
        return -1;
    }
    log("1.create server ok......");
    Exception::GetInstance()->Init(EVENT_PORT,nullptr);
    return thread_.Run(&NetServer::ServiceLoop,this,Thread::PRIORITY_HIGH);
#endif
    return 0;
}


// void NetServer::DeInit() { 
//     if(server_){server_->Close();delete server_;server_=nullptr;}
// }

int NetServer::SendResponse(Response *response, int fd) {  
    if (fd != -1) {

        int size = sizeof(Response) + ntohl(response->length);
        int ret =  tcp_send(fd, (void *)response, size);
        if(ret <= 0) {
            log("1.socket disconnecting...when send response.!!!!!!");
            // tcp_log("客户端断开连接 (端口 %s:%d, fd=%d)", cfg->bind_ip, cfg->port, current_fd);    
        }
        return 0;
    } else {
        log("1.No client connected !!!!!!");
        return FAIL;
    }
}
// int NetServer::SendResponse(ClassResponse *response, int fd) {  
//     Response *res = response->GetResponse();
//     SendResponse(res, fd);
//     return 0;
// }

// void NetServer::ReportUnknowRequest(Request* request, int fd) {  
//     log("1.ReportUnknowRequest %d", request->index);
//     ClassRequest Request_t(request);
//     ClassResponse response(sizeof(int));
//     int ret = -1;
//     ret = htonl(ret);
//     response.WritePayload(&ret, 0, sizeof(int));
//     response.WriteCount(Request_t.GetCount());
//     ret = SendResponse(&response, fd);
// }

void NetServer::ProcMessage(char * msg, int map_entry_id, int ori_dev_id, int index, int length, int head_len) {  
    
    NetServer::NAnswerMapEntry *map_entry;
    auto& current_map  = map_entry_[map_entry_id];
    auto it = current_map.find(index);
    if (it != current_map.end()) {
        map_entry = &it->second;
        tcp_log("#####index: 0x%x msg: 0x%lx\r\n", index, *(uint64_t *)((char *)msg+head_len));
          
        protocol_parse(map_entry->protocol_name, map_entry->protocol_instance, (char *)msg+head_len,length);
        map_entry->protocol_name?(this->*map_entry->func)(map_entry->protocol_instance):(this->*map_entry->func)(msg+head_len);
        // map_entry->protocol_name?(this->*map_entry->func)(map_entry->protocol_instance):(this->*map_entry->func)(msg);
    }
}

int NetServer::Uart_Send_Recv_data(int channel, unsigned char *data_buffer, unsigned char *Recv_buffer, int len) {
    int ret = 0;
    if ((len < 0) || (channel < 0) || (data_buffer == NULL) || (channel >= TTYUL_NUM)) {
        LOG_ERROR("", "send data len is error");
        return -1;
    }

    if (ttyUL_[channel] == nullptr) {
        LOG_ERROR("", "UART channel %d not initialized", channel);
        return -1;
    }

#if 0
    LOG_DEBUG("", "uart%d send data:", channel);
    for (int i = 0; i < len; i++) {
        printf("%02x ", data_buffer[i]);
    }
    printf("\n");
#endif

    ret = ttyUL_[channel]->Write_SelectData(200);
    if (ret > 0) {
        ret = ttyUL_[channel]->WriteNoBlock((char *)data_buffer, len);
        if (ret < 0) {
            LOG_WARN("", "uart write error");
            return -1;
        }
    }

    return 0;
}

int NetServer::Uart_Trans_msg(char * msg, int uart_index, int len)
{
    if((msg == NULL) || (len < 0))
    {
        return -1;
    }

    ttyUL_[uart_index] = new Duart(uart_index,true);
    if (ttyUL_[uart_index] != nullptr) {
        ttyUL_[uart_index]->Init(115200);
    }

    int ret = Uart_Send_Recv_data(0, (unsigned char*)msg, nullptr, len);
    
    // 清理资源
        if (ttyUL_[uart_index] != nullptr) {
            delete ttyUL_[uart_index];
            ttyUL_[uart_index] = nullptr;
        }
}
int NetServer::Trans_msg(char * msg, int ori_port_id, int port_group)
{
    if(msg == NULL)
    {
        return -1;
    }
    Request *request = (Request *)msg;
    unsigned short ori_index, des_index;
	int size = request->length;

	ori_index = (request->ori_index);
	des_index = (request->des_index); 
    if(des_index == MINE_INDEX)
	{
		LOG_WARN("","Msg give me !!!");
		return 0;
	}

	int port_id_tar = find_portconfig(GetTcpManager(), des_index, port_group);
	if(port_id_tar == -1)
	{
		LOG_WARN("","Msg trans not find port [0x%x]->[0x%x]!!!", ori_index, des_index);
		return -2;
	}	
	if(-1 == tcp_send(GetTcpManager()->configs[port_id_tar].conn.fd, msg, size + sizeof(Request)))
	{
		LOG_ERROR("","Msg trans send failed !!!");
		return -1;
	}
}

int NetServer::Net_Trans_msg(char * msg, int des_port_id, int port_group, int len)
{
    if((msg == NULL) || (len < 0))
    {
        return -1;
    }

	int port_id_tar = find_portconfig(GetTcpManager(), des_port_id, port_group);
	if(port_id_tar == -1)
	{
		LOG_WARN("","Msg trans not find port [0x%x]!!!", des_port_id);
		return -2;
	}	
	if(-1 == tcp_send(GetTcpManager()->configs[port_id_tar].conn.fd, msg, len))
	{
		LOG_ERROR("","Msg trans send failed !!!");
		return -1;
	}
}

#if DEBUG_NET_MAIN_FUNC
int NetServer::Printf_request_508_ctrl_camer_power(void *arg)
{
    printf("\r\n#######-----Printf_request_508_ctrl_camer_power-----#####\r\n");
    Cmd_508_ctrl_camer_power_t *cmd_508_ctrl_camer_power_arg = (Cmd_508_ctrl_camer_power_t *)arg;
    printf("\r\ncmd_508_ctrl_camer_power_arg : \r\n\
    cmd: [0x%x] crc: [0x%x]\r\n", cmd_508_ctrl_camer_power_arg->cmd, cmd_508_ctrl_camer_power_arg->crc);
}

int NetServer::Printf_request_508_ctrl_board_power(void *arg)
{
    tcp_log("\r\n#######-----Printf_request_508_ctrl_board_power----#####\r\n");
    int cmd = *(int *)arg;
    char crc = *(char *)((char *)arg + 4);
    tcp_log("\r\ncmd_508_ctrl_board_power_arg : \r\n\
    cmd: [0x%x] crc: [0x%x]\r\n", cmd, crc);
}

int NetServer::Printf_request_test_ai(void *arg)
{
    printf("\r\n####### ai_printf_pack #####\r\n");
    Cmd_ai_t  *cmd_st_arg = (Cmd_ai_t *)arg;
   
    if(cmd_st_arg->ai != NULL)
    {
        printf("\r\ncmd_process_arg : \r\n\
        cmd_st_.cmd: [0x%x] \r\n\
        cmd_st_.count: [0x%x] \r\n\
        cmd_st_.phyaddr: [0x%lx] \r\n\
        cmd_st_.ai: [0x%s] size:[%ld]\r\n",
        cmd_st_arg->cmd, cmd_st_arg->count, (long unsigned int)cmd_st_arg->phyaddr, cmd_st_arg->ai, strlen(cmd_st_arg->ai));
        
        for(int i = 0; i < 20; i++)
            printf("cmd_st_.ai: [0x%x] \r\n", *(cmd_st_arg->ai + i));
    }  
}
int NetServer::Camera_Ctrl(void *arg)
{
    
    return 0;
}

int NetServer::Printf_request_test_ctl(void *arg)
{
    printf("#######-----ctl_printf_pack-----#####\r\n");
    Cmd_ctl_t *cmd_st_arg = (Cmd_ctl_t *)arg;
    
    if(cmd_st_arg->ctl != NULL)
    printf("\r\ncmd_process_arg : \r\n      cmd_st_.cmd: [0x%x] \r\n      cmd_st_.ctl: [%s] \r\n",
     cmd_st_arg->cmd, cmd_st_arg->ctl);

     return 0;
}

//直接透传
void NetServer::AI_ProcMessage(char *msg_data, int fd, int len){
    int ret = -1;

    ret = tcp_send(fd,msg_data,len);
    if(ret < 0){
        printf("AI TCP Transform failed!\n");
        return;
    }
    printf("AI TCP Transform success!\n");
} 

/**
 * @brief 508主控板电源控制回调接口
 * @param [in] arg: Cmd_Master_Ctl_t指针
 * @return int, 0:成功，-1:失败
 */
int NetServer::master_508_ctrl_power(void *arg){

    if (!arg) {
        FWLOG_ERROR("Invalid param!");
        return -1;
    }

    Cmd_Master_Ctl_t *master_ctrl = (Cmd_Master_Ctl_t *)arg;

    /**
     * @brief 电源控制指令ID枚举
     */
    typedef enum CtrlPowerIndexEnumType_e {
        CTRL_POWER_CAMERA = 0x0000,             /**< 相机电源控制 */
        CTRL_POWER_INTERFACE_1 = 0x0001,        /**< 接口板1电源控制 */
        CTRL_POWER_INTERFACE_2 = 0x0002,        /**< 接口板2电源控制 */
        CTRL_POWER_INTERFACE_3 = 0x0003,        /**< 接口板3电源控制 */
        CTRL_POWER_SAVE = 0x0004,               /**< 存储板电源控制 */
        CTRL_POWER_AI = 0x0005,                 /**< AI板电源控制 */
    }CtrlPowerIndexEnumType_e;

    int regValue = 0;
    int regAddr = 0;
    int ret = 0;

    FWLOG_INFO("device_id:%x; index:%x; cmd:%x",master_ctrl->device_id,master_ctrl->index,master_ctrl->cmd);

    do {
        auto fpgaMan = hardware::FpgaMan::GetInstance();
        if (!fpgaMan) {
            FWLOG_ERROR("Get hardware::FpgaMan instance failed!");
            ret = -1;
            break;
        }

        switch(master_ctrl->index){
            case CTRL_POWER_CAMERA: {
                regValue = (master_ctrl->cmd == 0xFF) ? 1 : 0;
                regAddr = 0x0000;   // TODO: 相机控制地址暂时未知，不设置相机

                ctrlTelemetryData_.photo_power_status = master_ctrl->cmd;
                break;
            }
            case CTRL_POWER_INTERFACE_1: {
                regValue = (master_ctrl->cmd == 0xFF) ? 1 : 0;
                regAddr = 0x0100;
                fpgaMan->WriteFpga(regAddr, regValue);
                FWLOG_INFO("Write fpga addr:%04x, value:%d\r\n", regAddr, regValue);
                break;
            }
            case CTRL_POWER_INTERFACE_2: {
                regValue = (master_ctrl->cmd == 0xFF) ? 1 : 0;
                regAddr = 0x0104;
                fpgaMan->WriteFpga(regAddr, regValue);
                FWLOG_INFO("Write fpga addr:%04x, value:%d\r\n", regAddr, regValue);
                break;
            }
            case CTRL_POWER_INTERFACE_3: {
                regValue = (master_ctrl->cmd == 0xFF) ? 1 : 0;
                regAddr = 0x0108;
                fpgaMan->WriteFpga(regAddr, regValue);
                FWLOG_INFO("Write fpga addr:%04x, value:%d\r\n", regAddr, regValue);
                break;
            }
            case CTRL_POWER_SAVE: {
                regValue = (master_ctrl->cmd == 0xFF) ? 1 : 0;
                regAddr = 0x0110;
                fpgaMan->WriteFpga(regAddr, regValue);

                ctrlTelemetryData_.save_power_status = master_ctrl->cmd;

                FWLOG_INFO("Write fpga addr:%04x, value:%d\r\n", regAddr, regValue);
                break;
            }
            case CTRL_POWER_AI:
                regValue = (master_ctrl->cmd == 0xFF) ? 1 : 0;
                regAddr = 0x010C;
                fpgaMan->WriteFpga(regAddr, regValue);
                FWLOG_INFO("Write fpga addr:%04x, value:%d\r\n", regAddr, regValue);
                break;

            default: {
                FWLOG_ERROR("Unknow type cmd ID!");
                ret = -1;
                break;
            }
        }
    } while (0);
    
    return ret;
}

/**
 * @brief 508主控板遥测回调接口
 * @param [in] arg: Cmd_Master_Ctl_t指针
 * @return int, 0:成功，-1:失败
 */
int NetServer::master_508_ctrl_telemetry(void *arg)
{
    if (!arg) {
        FWLOG_ERROR("Invalid param!");
        return -1;
    }

    int ret = 0;
    Cmd_Master_Ctl_t *master_ctrl = (Cmd_Master_Ctl_t *)arg;
    unsigned char telemetryBuf[256] = {0};
    int pos = 0;
    const uint16_t frameHead = 0xEBA0;
    static uint16_t countNum = 0;

    /**
     * @note 命令长度暂不明确，暂定 设备ID(1) + 指令ID(2) + 数据内容(3) = 6
     */
    const uint8_t cmdLen = 6;

    uint8_t crc = 0;
    int crcOffset = 0;
    network::NetSocketDeviceParamType_t netSocketParam = this->GetNetSocketDeviceParam();

    do {

        Cmd_Frame_Data_t Cmd_Frame_Data = {
            .crc_status = 0,
            .photo_power_status = ctrlTelemetryData_.photo_power_status,
            .save_power_status = ctrlTelemetryData_.save_power_status
        };

        memset(telemetryBuf, 0x0, sizeof(telemetryBuf));

        memcpy(telemetryBuf + pos, &frameHead, sizeof(uint16_t));
        pos += sizeof(uint16_t);
        memcpy(telemetryBuf + pos, &countNum, sizeof(uint16_t));
        pos += sizeof(uint16_t);
        memcpy(telemetryBuf + pos, &cmdLen, sizeof(uint8_t));
        pos += sizeof(uint8_t);

        /**
         * @note CRC计算范围暂不清楚，暂定 设备ID(1) + 指令ID(2) + 数据内容(3)
         */
        crcOffset = pos;

        memcpy(telemetryBuf + pos, &master_ctrl->device_id, sizeof(uint8_t));
        pos += sizeof(uint8_t);
        memcpy(telemetryBuf + pos, &master_ctrl->index, sizeof(uint16_t));
        pos += sizeof(uint16_t);
        memcpy(telemetryBuf + pos, &Cmd_Frame_Data.crc_status, sizeof(uint8_t));
        pos += sizeof(uint8_t);
        memcpy(telemetryBuf + pos, &Cmd_Frame_Data.photo_power_status, sizeof(uint8_t));
        pos += sizeof(uint8_t);
        memcpy(telemetryBuf + pos, &Cmd_Frame_Data.save_power_status, sizeof(uint8_t));
        pos += sizeof(uint8_t);

        crc = sum_crc(telemetryBuf + crcOffset, pos - crcOffset);
        memcpy(telemetryBuf + pos, &crc, sizeof(uint8_t));
        pos += sizeof(uint8_t);

        countNum ++;

        ret = tcp_send_all(netSocketParam.fd, (char *)telemetryBuf, pos);
        if (ret < 0) {
            FWLOG_ERROR("Tcp send all ctrl telemetry data failed!");
            ret = -1;
            break;
        }

    } while (0);

    return ret;
}


/**
 * @brief 508主控板相机控制接口
 * @param [in] arg: Cmd_Master_Ctl_t指针
 * @return int, 0:成功，-1:失败
 */
int NetServer::master_508_ctrl_camera(void *arg)
{
    if (!arg) {
        FWLOG_ERROR("Invalid param!");
        return -1;
    }

    Cmd_Master_Ctl_t *master_ctrl = (Cmd_Master_Ctl_t *)arg;

    /**
     * @brief 相机控制指令ID枚举
     */
    typedef enum CtrlCameraIndexEnumType_e {
        CTRL_CAMERA_1 = 0x0200,             /**< 相机1控制 */
        CTRL_CAMERA_2 = 0x0201,             /**< 相机2控制 */
        CTRL_CAMERA_3 = 0x0202,             /**< 相机3控制 */
        CTRL_CAMERA_4 = 0x0203,             /**< 相机4控制 */
        CTRL_CAMERA_5 = 0x0204,             /**< 相机5控制 */
        CTRL_CAMERA_6 = 0x0205,             /**< 相机6控制 */
        CTRL_CAMERA_7 = 0x0206,             /**< 相机7控制 */
        CTRL_CAMERA_8 = 0x0207,             /**< 相机8控制 */
    }CtrlCameraIndexEnumType_e;

    int ret = 0;
    int cameraSelect = 0;

    FWLOG_INFO("device_id:%x; index:%x; cmd:%x",master_ctrl->device_id,master_ctrl->index,master_ctrl->cmd);

    do {
        auto interfaceProtocol = InterFace_Protocol::GetInstance();
        if (!interfaceProtocol) {
            FWLOG_ERROR("Get InterFace_Protocol instance failed!");
            ret = -1;
            break;
        }

        switch(master_ctrl->index) {
            case CTRL_CAMERA_1: { cameraSelect = 0; break; }
            case CTRL_CAMERA_2: { cameraSelect = 1; break; }
            case CTRL_CAMERA_3: { cameraSelect = 2; break; }
            case CTRL_CAMERA_4: { cameraSelect = 3; break; }
            case CTRL_CAMERA_5: { cameraSelect = 4; break; }
            case CTRL_CAMERA_6: { cameraSelect = 5; break; }
            case CTRL_CAMERA_7: { cameraSelect = 6; break; }
            case CTRL_CAMERA_8: { cameraSelect = 7; break; }
            default: { 
                FWLOG_ERROR("Unknow ctrl camera cmdId!");
                return -1;
            }
        }

        ret = interfaceProtocol->Select_Photo(cameraSelect);
        if (ret < 0) {
            FWLOG_ERROR("InterFace_Protocol select photo failed!");
            ret = -1;
            break;
        }

    } while (0);

    return ret;
}


IMPLEMENT_SINGLETON(NetServer_AI)

IMPLEMENT_SINGLETON(NetServer_Save)

IMPLEMENT_SINGLETON(NetServer_User)
#endif
}; /*namespace network*/
