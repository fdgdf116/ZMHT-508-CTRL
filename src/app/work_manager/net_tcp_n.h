
#ifndef __TCP_SOCKET_H_
#define __TCP_SOCKET_H_
#include "common.h"
#include "config_typedef.h"
#include "util.h"
// #include "cmd_analysis.h"

#define MAX_CONFIG_LINE_LENGTH      256
#define MAX_CONFIG_SECTIONS         10
#define BUFFER_SIZE                 1024//0x800000
#define TIMEOUT_DEFAULT             5000
namespace network {
class NetServer;
class Exception;
}
// const int head_len = 16;
typedef struct TcpManager_ TcpManager;

typedef enum {
    SOCKET_STATE_DISCONNECTED,
    SOCKET_STATE_LISTENING,
    SOCKET_STATE_CONNECTING,
    SOCKET_STATE_CONNECTED
} SocketState;

typedef struct TcpConnection_{
    int fd;                     // 套接字文件描述符
    struct sockaddr_in addr;    // 地址信息
    SocketState state;          // 当前状态
    time_t last_activity;       // 最后活动时间
    int port;
    int timeout;                // 超时时间(毫秒)
} TcpConnection;

typedef struct PortConfig_{
    int dev_id;
    int port_id;
    int port;                   // 端口号
    int is_server;              // 是否为服务器模式
    char bind_ip[16];           // 服务器模式的绑定IP
    char remote_ip[16];         // 客户端模式的目标IP
    int remote_port;            // 客户端模式的目标端口
    int timeout;                // 超时时间(毫秒)
    int max_conn;               // 最大连接数
    TcpConnection conn;         // 单一连接对象
    pthread_t thread_id;        // 端口线程ID
    pthread_mutex_t lock;       // 互斥锁
    NETMode net_port;           // 协议模式: TCP/UDP
    int map_entry_id;           // 协议索引
    int listen_fd;
    network::NetServer* net_server;
    network::Exception* exception;  // 添加 Exception 实例指针
    TcpManager *manager;
    int has_conflict;           // 标记是否存在冲突
    int head_len;
    int proc_head_index;

} PortConfig;

struct TcpManager_{
    PortConfig *configs;                    // 端口配置数组
    int config_count;                       // 端口数量
    int port_index[3][MAX_PORT_NUM+1] = {-1};    // 端口索引数组，暂时无用
    int running;                            // 运行状态
    network::NetServer* net_server;         // 添加 NetServer 实例指针
};

typedef struct HeadProtocol_{
    int len;
    int (*Frame_head_proc_)(char *, int, int *);
    int (*Frame_vaild_proc_)(char *, int, PortConfig);
}HeadProtocol;

/**
 * @brief 网络线程创建Arg参数结构体
 */
typedef struct PthreadArgType_t {
    PortConfig *portConfig;
    network::NetServer *netServer;
}PthreadArgType_t;


extern int (*Frame_head_proc_[PTOTOCOL_NUM+1])(char *, int, int *);
extern int (*Frame_vaild_proc_[PTOTOCOL_NUM+1])(char *, int, PortConfig);


static int radio_event_port_id = -1;
void tcp_log_old(const char *format, ...);

#define tcp_log(fmt, ...) \
    do { char tmp_[256] = {0}; tcp_log_old("%s: %s [L:%d]: " fmt "",tmp_,__func__, __LINE__, ##__VA_ARGS__); } while (0);

// int tcp_manager_init(TcpManager *manager, const char *config_file, network::NetServer* server, int head_len[PTOTOCOL_NUM], int (*frame_head_proc[PTOTOCOL_NUM])(char *, int, int *), int (*frame_vaild_proc[PTOTOCOL_NUM])(char *, int, PortConfig));
int tcp_manager_init(TcpManager *manager, const char *config_file, network::NetServer* server, int index, HeadProtocol head_proc_t);

int tcp_send_all(int fd, const void* buffer, int size);
int tcp_parse_config(const char *filename, PortConfig **configs, int *config_count, int index);
int tcp_create_server(PortConfig *cfg);
int tcp_create_client(PortConfig *cfg);
int tcp_is_alive(int fd);
int tcp_recv(int fd, void *buffer, int size);
int tcp_send(int fd, const void *buffer, int size);
void tcp_set_timeout(int fd, int recv_timeout, int send_timeout);
int tcp_set_keepalive(int fd, int idle, int interval, int count);
int tcp_accept_connection(PortConfig *cfg);
void *tcp_server_thread(void *arg);
void *tcp_client_thread(void *arg);
void tcp_manager_close(TcpManager *manager);
void safe_tcp_close(TcpManager* manager);
void create_config_file(const char *filename);
int find_portconfig(TcpManager *manager, int dev_id, int port_group);

int udp_create_server(PortConfig *cfg);
int udp_create_client(PortConfig *cfg);
int udp_recvfrom(int fd, void *buffer, int size, struct sockaddr_in *src_addr);
int udp_sendto(int fd, const void *buffer, int size, const struct sockaddr_in *dest_addr);
void *udp_server_thread(void *arg);
void *udp_client_thread(void *arg);

#endif