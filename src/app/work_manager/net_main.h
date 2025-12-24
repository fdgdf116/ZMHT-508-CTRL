#ifndef __NET_MAIN_H_
#define __NET_MAIN_H_

// #include "n_cmd.h"
#include <iostream>
#include <string>
#include <map>
#include "logger.h"

#include "config_typedef.h"
#include "util.h"
#include "net_tcp_n.h"
#include "cmd_analysis.h"
#include "proc_description.h"
#include "duart.h"
#include "u_single.h"

namespace network {
using namespace std;
using namespace hardware;
struct NAnswerMapEntry;

#define TTYUL_NUM 1

/**
 * @brief 网络套接字设备参数结构体
 */
typedef struct NetSocketDeviceParamType_t {
	int fd;

	/* othre param */
}NetSocketDeviceParamType_t;

class NetServer {
public:
    NetServer();
	~NetServer() {
		if(data_buffer_) {
			free(data_buffer_);
			data_buffer_ = nullptr;
		}
	}
    void DeInit();
    int Init(int map_entry_id);

#if DEBUG_TCP_MODE

	int Trans_msg(char * msg, int ori_port_id, int port_group);
	int Net_Trans_msg(char * msg, int des_port_id, int port_group, int len);
	int Uart_Trans_msg(char * msg, int uart_index, int len);
	// void ProcMessage(char * msg, int map_entry_id, int ori_dev_id);
	void ProcMessage(char * msg, int map_entry_id, int ori_dev_id, int index, int length, int head_len);
	void Request_508_ProcMessage(char * msg, int map_entry_id, int ori_dev_id);
	TcpManager * GetTcpManager(){return &tcp_socket_manager_;};
	void AI_ProcMessage(char *msg_data, int fd, int len); 
#else
	void ProcMessage(char * msg);
#endif
private:
    typedef int (NetServer::*CallBack)(Request *);
	typedef void (NetServer::*NCallBack)(void *);

	typedef struct {
		const char *protocol_name;
		void *protocol_instance;
        int ( NetServer::*func)(void *);
    }NAnswerMapEntry;

	static std::map<short, NetServer::NAnswerMapEntry> map_entry_[MAP_ENTRY_NUM];
	static HeadProtocol head_proc_[PTOTOCOL_NUM];
	Duart* ttyUL_[TTYUL_NUM] = {nullptr};

	Cmd_ai_t ai_t_;
	Cmd_ctl_t ctl_t_;
	Cmd_508_ctrl_camer_power_t Cmd_508_ctrl_camer_power_t_;
	Cmd_Master_Ctl_t Cmd_Master_Ctl_t_;

	TcpManager tcp_socket_manager_;
	char * data_buffer_ = nullptr;
	unsigned long buffer_size_ = 0;
	int map_entry_id_ = 0;
	int down_channel_;

	int is_start_replay_fiber_ = 0;
	int Uart_Send_Recv_data(int channel, unsigned char *data_buffer, unsigned char *Recv_buffer, int len);

	int Printf_request_test(Request *request);
	int SendResponse(Response *response, int fd);
	// int SendResponse(ClassResponse *response, int fd);
	void ReportUnknowRequest(Request* request, int fd);

//////////////////////////////////////////////////////////////////////////////

	int Printf_request_test(void *arg);
	int Printf_request_test_ai(void *arg);
	int Printf_request_test_ctl(void *arg);
	int Printf_request_508_ctrl_camer_power(void *arg);
	int Printf_request_508_ctrl_board_power(void *arg);

public:
	/**
	 * @brief 设置设备网络套接字参数
	 * @note 目前仅用于net_main获取网络设备的fd
	 * @param [in] param: 设置参数
	 */
	void SetNetSocketDeviceParam(NetSocketDeviceParamType_t param)
	{
		netSocketDevParam_[this->map_entry_id_] = param;
	}

	/**
	 * @brief 获取设备网络套接字参数
	 * @note 目前仅用于net_main获取网络设备的fd
	 * @return NetSocketDeviceParamType_t 获取参数
	 */
	NetSocketDeviceParamType_t GetNetSocketDeviceParam(void)
	{
		return netSocketDevParam_[this->map_entry_id_];
	}

private:
	/**
	 * @brief 508主控板遥测回调接口
	 * @param [in] arg: Cmd_Master_Ctl_t指针
	 * @return int, 0:成功，-1:失败
	 */
	int master_508_ctrl_telemetry(void *arg);

	/**
	 * @brief 508主控板电源控制接口
	 * @param [in] arg: Cmd_Master_Ctl_t指针
	 * @return int, 0:成功，-1:失败
	 */
	int master_508_ctrl_power(void *arg);

	/**
	 * @brief 508主控板相机控制接口
	 * @param [in] arg: Cmd_Master_Ctl_t指针
	 * @return int, 0:成功，-1:失败
	 */
	int master_508_ctrl_camera(void *arg);

	
	int Ctrl_Save_RecordStart(void *arg);
	int Ctrl_Save_RecordStop(void *arg);
	int Ctrl_Save_DeleteFile(void *arg);
	int Get_Save_FileList(void *arg);
	int Ctrl_Save_AIRecordCtrl(void *arg);

	int Save_Resp_transAI(void *arg);

private:
	Cmd_Frame_Data_t ctrlTelemetryData_;					/**< 主控遥测数据 */
	NetSocketDeviceParamType_t netSocketDevParam_[3];		/**< 设备网络套接字参数 */

private:
	int Camera_Ctrl(void *arg);
	void Initialize_Instances();


};


class NetServer_AI : public NetServer {
public:
	NetServer_AI(){
		Init(0);
	}
	~NetServer_AI(){

	}
	

	DECLARE_SINGLETON(NetServer_AI)
};

class NetServer_Save : public NetServer {
public:
	NetServer_Save(){
		Init(1);
	}
	~NetServer_Save(){

	}
	

	DECLARE_SINGLETON(NetServer_Save)
};

class NetServer_User : public NetServer {
public:
	NetServer_User(){
		Init(2);
	}
	~NetServer_User(){

	}
	

	DECLARE_SINGLETON(NetServer_User)
};

} /* namespace network */

#endif /* __NET_MAIN_H_ */