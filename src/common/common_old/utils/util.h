#ifndef  __UTIL_H_
#define  __UTIL_H_

#include <iostream>
#include <string>
#include "proc_description.h"

/**
 * @note TODO: 路径暂时使用bin/相对路径，由于程序会从脚本启动，后续修改为绝对路径
 */
#define TCP_CONFIG_PATH          "../config/NetConfig/tcp_config_tar.ini"

//////////////////////////////////////////////////////
#define DE_HEAD_PROC             0

#define MAP_ENTRY_NUM        3
#define PTOTOCOL_NUM        3

typedef enum {
    NETMODE_TCP = 0,
    NETMODE_UDP = 1
} NETMode;


enum{CMD_INDEX        =   0,		/* 命令端口 */
    DATA_INDEX        =   1,	    /* 数据端口 */
    EVENT_INDEX       =   2,		/* 事件端口 */
    // END_INDEX      =  -1,		/* */
    // INDEX_RES_PARA			    /*保留参数大小*/
    }; //port端口功能索引

enum{AI_INDEX       =   0,	    /* AI板 */
    CTL_INDEX       =   1,		/* 主控板 */
    SAVE_INDEX      =   3,		/* 存储板 */
    USER_INDEX      =   2,		/* 用户板 */
    

    END_INDEX       =   -1,		/*结束参数 -1字节*/
    INDEX_RES_PARA			    /*保留参数大小*/
    }; //设备标识索引

/////////////EVENT/////////////////

enum {
	EVENT_IFNO = 0, // 提示
	EVENT_WARN,     // 注意
	EVENT_ERROR,    // 错误
	EVENT_PANIC,    // 严重错误
};
enum{
	/* system init */
	OPEN_DMA_ERROR 		= 0x0101,
	NVME_READ_ERROR 	= 0x0102,
	NVME_WRITE_ERROR 	= 0x0103,
	SPAPE_FULL 			= 0x0104,
	RESERVED_MEM_ERROR 	= 0x0105,
	/* file */
	XML_NO_FOUND 		= 0x0201,
	INI_NO_FOUND 		= 0x0202,
	/* 运行状态 */
	LOSE_DMA_FREAM 		= 0x0401,
	CHANNEL_SEND_BYTE 	= 0x0402,
	FORMAT_RATE 		= 0x0403,
	REPLAY_WORK_STATE 	= 0x0404,
	DEV_DISCONNECT 		= 0x0405,
};
///////////////////////////////////////

typedef struct {
    int cmd;
    int count;
    u_int64_t phyaddr;
    char * ai;
}Cmd_ai_t;

typedef struct {
    int cmd;
    char * ctl;
}Cmd_ctl_t;

typedef struct{
    uint8_t device_id;
    uint16_t index;
    uint8_t cmd;
}Cmd_Master_Ctl_t;

typedef struct{
    uint8_t crc_status;
    uint8_t photo_power_status;
    uint8_t save_power_status;
}Cmd_Frame_Data_t;



static const field_descriptor_t cmd_ai_fields[] = {
    {"cmd",     FIELD_UINT32, offsetof(Cmd_ai_t, cmd),     0, 0},
    {"count",   FIELD_UINT32, offsetof(Cmd_ai_t, count),   0, 0},
    {"phyaddr", FIELD_UINT64, offsetof(Cmd_ai_t, phyaddr), 0, 0},
    {"ai",      FIELD_BUFFER, offsetof(Cmd_ai_t, ai),      0, 0},
    {"end",     FIELD_END,    0, 0, 0}
};

// Cmd_ctl_t 字段描述符
static const field_descriptor_t cmd_ctl_fields[] = {
    {"cmd", FIELD_UINT32, offsetof(Cmd_ctl_t, cmd), 0, 0},
    {"ctl", FIELD_UINT8, offsetof(Cmd_ctl_t, ctl), 0, 0},
    {"end", FIELD_END,    0, 0, 0}
};

static const protocol_descriptor_t cmd_ai_protocol = {
    "Cmd_ai_t",
    sizeof(Cmd_ai_t),
    cmd_ai_fields
};

static const protocol_descriptor_t cmd_ctl_protocol = {
    "Cmd_ctl_t", 
    sizeof(Cmd_ctl_t),
    cmd_ctl_fields
};

typedef struct {
    int cmd;
    char crc;
}Cmd_508_ctrl_camer_power_t;

static const field_descriptor_t cmd_508_ctrl_camer_power_fields[] = {
    {"cmd", FIELD_UINT32, offsetof(Cmd_508_ctrl_camer_power_t, cmd), 0, 0},
    {"crc", FIELD_UINT8, offsetof(Cmd_508_ctrl_camer_power_t, crc), 0, 0},
    {"end", FIELD_END,    0, 0, 0}
};


static const protocol_descriptor_t cmd_508_ctrl_camer_power_protocol = {
    "Cmd_508_ctrl_camer_power_t", 
    sizeof(Cmd_508_ctrl_camer_power_t),
    cmd_508_ctrl_camer_power_fields
};

static const field_descriptor_t cmd_master_fields[] = {
    {"device_id", FIELD_UINT8, offsetof(Cmd_Master_Ctl_t, device_id), 0, 0},
    {"index", FIELD_UINT16, offsetof(Cmd_Master_Ctl_t, index), 0, 0},
    {"cmd", FIELD_UINT8, offsetof(Cmd_Master_Ctl_t, cmd), 0, 0},
    {"end", FIELD_END,    0, 0, 0}
};

static const protocol_descriptor_t cmd_master_protocol = {
    "Cmd_Master_Ctl_t", 
    sizeof(Cmd_Master_Ctl_t),
    cmd_master_fields
};

static inline void register_all_protocols(void)
{
    // protocol_register(&cmd_ai_protocol);
    // protocol_register(&cmd_ctl_protocol);
    // protocol_register(&cmd_508_ctrl_camer_power_protocol);
    protocol_register(&cmd_master_protocol);
}

static unsigned char sum_crc(unsigned char *data, int len){
    unsigned char crc = 0;
    for(int i=0;i<len;i++){
        crc += data[i];
    }
    return crc;
}

static void byteswap16_inplace(uint8_t* buf, size_t len)
{
    size_t pairs = len / 2;  // 只处理成对的字节，多余 1 个就留着不动
    for (size_t i = 0; i < pairs; ++i) {
        size_t idx = i * 2;
        uint8_t tmp     = buf[idx];
        buf[idx]        = buf[idx + 1];
        buf[idx + 1]    = tmp;
    }
}
#endif






