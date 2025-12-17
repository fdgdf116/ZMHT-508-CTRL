#ifndef __CMD_ANALYSIS_H_
#define __CMD_ANALYSIS_H_
#include <stdint.h>
#include <endian.h>
#include "net_tcp_n.h"
#include "common.h"
#include "proc_description.h"

uint64_t ntohll(uint64_t netlonglong);
uint64_t htonll(uint64_t hostlonglong);
namespace network {
using namespace network;
using namespace std;
}
////////////////////////////////////////////
#if 0
const int MESSAGE_HEAD_SIZE = 20;

#define EVENT_CODE           0x06CCF0FF //事件无回包
#define CMD_CODE             0x03CCF0FF //事件无回包
#define DATA_RESP_CODE       0x1BCCF0FF
#define DATA_CODE            0x1ACCF0FF
#define CMD_RESP_CODE        0x05CCF0FF

typedef struct Request_ {//
	int cmd_code;         // 命令同步字
	int length;           // 命令数据长度
	unsigned short count; // 命令计数器
	unsigned short index; // 命令类型
	unsigned int crc;   // 校验和
	unsigned short ori_index;
	unsigned short des_index;
}Request;
#endif

#define CMD_PORT        9009
#define EVENT_PORT      9011
#define DATA_PORT       9010

const int PROC_508_HEAD_SIZE = 2;

#define EVENT_508_CODE           0xEBA0 //事件无回包
#define CMD_508_CODE             0xEB90 //事件无回包

#define CMD_CODE             0x03CCF0FF
#define RES_CODE             0x05CCF0FF
#define DATA_RESP_CODE       0x1BCCF0FF
#define DATA_CODE            0x1ACCF0FF
#define CMD_RESP_CODE        0x05CCF0FF
#define EVENT_CODE           0x06CCF0FF //事件无回包

#pragma pack(push, 1)
typedef struct Request_508_proc_ {//
	unsigned short cmd_code;        // 头
	unsigned short count;           // 命令计数器
	unsigned char length;            // 命令长度
	unsigned char dev_id;           // 目的设备id
	unsigned short index;           // 指令类型
//   unsigned char *data;
//    unsigned char crc;              // 累加校验和   
}Request_508_proc;


typedef struct Request_InterFace_proc_{
    unsigned short cmd_code;        // 头
	unsigned short count;           // 命令计数器
	unsigned char length;            // 命令长度
	unsigned char dev_id;           // 目的设备id
	unsigned short index;           // 指令类型
//    unsigned char *data;
//    unsigned char crc;              // 累加校验和      
}Request_InterFace_proc;

enum{
    CTL_FLAG     	 =   0x00,		/*主控板*/
    SAVE_FLAG     	 =   0x10,		/*存储板*/
    BURNT_1_FLAG     =   0x20,		/*焦面板1*/
    BURNT_2_FLAG     =   0x21,		/*焦面板2*/
    BURNT_3_FLAG     =   0x22,		/*焦面板3*/
	AI_FLAG     	 =   0x30,	    /*AI板*/
	RADIO_FLAG		 =	 0x40,	    /*电台*/
	PROCE_UNIT_FLAG	 =	 0x50,      /*处理单元*/
	USER_DEV_FLAG	 =	 0x60,      /*用户设备*/

    END_FLAG     	 =   0xff,		/*结束参数 -1字节*/
    MINE_INDEX       =   CTL_FLAG,

    FLAG_RES_PARA			        /*保留参数大小*/
    };

enum InterFace_CMD{
    CMD_START_PHOTO = 0x0000,
    CMD_PHOTO_MODE_SELECT = 0x0001,
    CMD_PHOTO_KB_CALIB_ENABLE = 0x0100,
    CMD_PHOTO_TDI_CALIB_ENABLE = 0x0200,
    CMD_PHOTO_CALIBE_ENABLE = 0X0300,  
    CMD_PHOTO_FRAME_EXT = 0x0400,
    CMD_PHOTO_CHANNEL_SELECT = 0x0401,
    CMD_PHOTO_TRIGGER_CYCLE_SELECT = 0x0500,
    CMD_PHOTO_TRIGGER_CYCLE_FIXED = 0x0501,
    CMD_END = 0xFFFF
};

enum AI_CMD{
    CMD_FPGA = 0x0000,
    CMD_AI = 0x0100,
    CMD_AI_START_DETECT = 0x0200,
    CMD_AI_IMAGE_TRANS = 0x0300,
    CMD_AI_STATUS_GET = 0x0400,
    CMD_AI_END = 0xFFFF
};
////////////////////////////////////////////
const int MESSAGE_HEAD_SIZE = 20;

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
////////////////////////////////////////////
#define GNSS_HEAD 0xAAAA
const int GNSS_HEAD_LEN = 6;

typedef struct Head_frame_
{
    // unsigned char head[2];        //帧头
    unsigned short head;             //帧头
    unsigned short MessageType;      //消息id 这里是6 16进制还是10进制
    unsigned short MessageLen;       //消息长度, 不计算 上6字节
}Head_frame;

enum{
    GNSS_frame_CMD      		=		 0x6,		    /* */
    WS_frame_CMD        		=		 0x5,		    /* */
    Gnss_MSG_frame_CMD			=		 0x106,		/* */
    Imu_MSG_frame_CMD			=		 0x107,		/* */
    Ws_MSG_frame_CMD			=		 0x105,		/* */
    Pos_MSG_frame_CMD			=		 0x208,		/* */
    
    RES_PARA_CMD			/*保留参数大小*/
    };

typedef struct GNSS_frame_
{
    // unsigned char head[2];        //帧头
    // unsigned short MessageType;   //消息id 这里是6 16进制还是10进制
    // unsigned short MessageLen;    //消息长度, 不计算 上6字节
    unsigned char DataLen;           //有效数据长度(pBuff长度)
    unsigned char pBuffer[500];   //有效数据,不足补零
    unsigned char ReserveArr[5];     //预留
    unsigned short crc;           //
}GNSS_frame;

typedef struct WS_frame_
{
    // unsigned char head[2];              //帧头
    // unsigned short MessageType;         //消息id 这里是5
    // unsigned short MessageLen;          //消息长度, 不计算 上6字节

    unsigned short Year;
    unsigned char Mon;
    unsigned char Day;
    unsigned char Hour;
    unsigned char Min;
    unsigned short Ms;              //毫秒

    unsigned short Reserve;         //预留

    unsigned int RLEnSpeed;         //左后脉冲计数
    unsigned int RREnSpeed;         //右后脉冲计数
    unsigned int FLEnSpeed;         //左前脉冲计数
    unsigned int FREnSpeed;         //右前脉冲计数

    unsigned char Flag;             //4个WS数据有效标识

    unsigned char ReserveArr[5];           //预留
    unsigned short crc;                 //
}WS_frame;

typedef struct Gnss_MSG_frame_
{
    // unsigned char head[2];              //帧头
    // unsigned short MessageType;         //消息id 这里是106
    // unsigned short MessageLen;          //消息长度, 不计算 上6字节

    unsigned short Reserve1;            //预留
    int Week;                           //
    int Reserve2;                       //预留

    double WeekSecond;
    double BLH;                         //经纬高
    double DeltaENH;                    //东北天位置标准差
    double VENH;                        //东北天速度
    double DeltaVENH;                   //东北天速度标准差
    int Quality;                        //GNSS定位质量 0,1,2,3,4
    int Reserve3;                       //预留
    int Type;                           //定位类型：
                                        //EVENT(Image/INS): 0; GNSS Base: 1; GNSS 
                                        //Rove: 2; INS: 3; GNSS/INS: 10; WS/INS: 11;
                                        //ZUPT: 12; TS/INS: 13; Lidar/INS: 14
                                        

    unsigned char ReserveArr[6];        //预留
    unsigned short crc;                 //
}Gnss_MSG_frame;

typedef struct Imu_MSG_frame_
{
    // unsigned char head[2];              //帧头
    // unsigned short MessageType;         //消息id 这里是107
    // unsigned short MessageLen;          //消息长度, 不计算 上6字节

    unsigned short Reserve1;            //预留
    int Week;                           //
    int Reserve2;                       //预留

    uint64_t WeekSecond;                  //GPST second
    double GyroX;                       //X轴陀螺
    double GyroY;                       //Y轴陀螺
    double GyroZ;                       //Z轴陀螺
    double AccX;                        //X轴加速度
    double AccY;                        //Y轴加速度
    double AccZ;                        //Z轴加速度
    
    unsigned char ReserveArr[6];        //预留
    unsigned short crc;                 //
}Imu_MSG_frame;

typedef struct Ws_MSG_frame_
{
    // unsigned char head[2];              //帧头
    // unsigned short MessageType;         //消息id 这里是105
    // unsigned short MessageLen;          //消息长度, 不计算 上6字节

    unsigned short Reserve1;            //预留
    int Week;                           //
    int Reserve2;                       //预留

    double WeekSecond;                  //GPST second
    double RLVelocity;                  //左后轮速
    double RRVelocity;                  //右后轮速
    double FLVelocity;                  //左前轮速
    double FRVelocity;                  //右前轮速

    unsigned char Flag;                 //WS数据有效标识按位使能, 
                                        //共4位由低到高位依次为左后, 右后, 左前, 右前

    unsigned char ReserveArr[5];        //预留
    unsigned short crc;                 //
}Ws_MSG_frame;

typedef struct Pos_MSG_frame_
{
    // unsigned char head[2];              //帧头
    // unsigned short MessageType;         //消息id 这里是208
    // unsigned short MessageLen;          //消息长度, 不计算 上6字节

    unsigned short Reserve1;            //预留
    int Week;                           //
    int Reserve2;                       //预留

    double WeekSecond;                  //GPST second

    int Type;                           //EVENT(Image/INS): 0; GNSS Base: 1; GNSS Rove: 2;
                                        //INS: 3; GNSS/INS: 10; WS/INS: 11; ZUPT: 12;
                                        //TS/INS: 13; Lidar/INS: 14
    int Reserve3;                       //预留

    double Longitude;                   //纬度 -180到180
    double Latitude;                    //经度 -90到90
    double Height;                      //高度
    double DeltaENH;                    //东北天位置标准差
    double Pitch;                       //俯仰角 -90到90
    double Roll;                        //横滚角 -180到180
    double Yaw;                         //航偏角 0到360
    double DeltaPRY;                    //欧拉角标准差

    unsigned char NSV1;                 //主天线 1 卫星数 默认为0
    unsigned char NSV2;                 //副天线 1 卫星数 默认为0
    unsigned char GnssState;            //GNSS定位状态 0：单点定位 1：差分定位，默认为1

    unsigned char ReserveArr[13];       //预留
    unsigned short crc;                 //
}Pos_MSG_frame;

typedef struct AI_Head_{

}AI_Head;

#pragma pack(pop)

int Request_508_vaild_proc(char * msg, int recv_len, PortConfig cfg);
void Request_508_ProcMessage(char * msg, int map_entry_id, int ori_dev_id);
int Request_508_head_proc(char * msg_head, int recv_len, int * vaild_len);


int Request_vaild_proc(char * msg, int recv_len, PortConfig cfg);
int Request_head_proc(char * msg_head, int recv_len, int * vaild_len);
void Request_ProcMessage(char * msg, int map_entry_id, int ori_dev_id);

void POS_ProcMessage(char * msg, int map_entry_id, int ori_dev_id);
int POS_head_proc(char * msg_head, int recv_len, int * vaild_len);
int POS_vaild_proc(char * msg, int recv_len, PortConfig cfg);

void POS_GNSS_Print(char * msg);
void POS_WS_Print(char * msg);
void POS_Gnss_MSG_Print(char * msg);
void POS_Imu_MSG_Print(char * msg);
void POS_Ws_MSG_Print(char * msg);
void POS_Pos_MSG_Print(char * msg);

int Request_AI_head_proc(char *msg, int recv_len, int *vaild_len);
int Request_AI_vaild_proc(char *msg, int recv_len, PortConfig cfg);

int Request_User_head_proc(char *msg, int recv_len, int *vaild_len);
int Request_User_vaild_proc(char *msg, int recv_len, PortConfig cfg);

#endif