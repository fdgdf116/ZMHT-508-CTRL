#include "net_tcp_n.h"
#include <assert.h>
#include <stdio.h>
#include "net_main.h" // 包含 NetServer 类的完整定义
#include "n_event.h" // 包含 NetEvent 类的完整定义
#include "devicemsgqueue.h"
int Deframe_head_proc(char * msg_head, int recv_len, int * vaild_len){ return 0;}
int Deframe_vaild_proc(char * msg, int recv_len, PortConfig cfg){ return 1;}
int (*Frame_head_proc_[PTOTOCOL_NUM+1])(char *, int, int *) = {Deframe_head_proc};
int (*Frame_vaild_proc_[PTOTOCOL_NUM+1])(char *, int, PortConfig) = {Deframe_vaild_proc};
std::map<int, unsigned char> tcp_device_id[3] = {
    { {0, 0x30} },  
    { {1, 0x10} },  
    { {2, 0x50} }   
};

// 日志函数
void tcp_log_old(const char *format, ...) {
    va_list args;
    va_start(args, format);
    
    char timestamp[20];
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", t);
    
    printf("[%s] ", timestamp);
    vprintf(format, args);
    printf("\n");
    va_end(args);
}

int tcp_send_all(int fd, const void* buffer, int size)
{
    const char* p = (const char*)buffer;
    int left = size;
    while (left > 0) {
        int n = send(fd, p, left, 0);
        if (n > 0) { p += n; left -= n; continue; }
        if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            usleep(1000);
            continue;
        }
        return -1;
    }
    return size;
}


int tcp_validate_configs(PortConfig *configs,  int tar_config_count) {
    PortConfig *tar_configs = &configs[tar_config_count];
    for (int i = 0; i < tar_config_count; i++) {
        PortConfig *cfg1 = &configs[i];
        
            // 跳过无效配置
            if (cfg1->conn.state == SOCKET_STATE_DISCONNECTED && cfg1->conn.fd == -1) {
                continue;
            }
            
            // 检查服务器-服务器冲突
            if (cfg1->is_server && tar_configs->is_server) {
                if (strcmp(cfg1->bind_ip, tar_configs->bind_ip) == 0 && cfg1->port == tar_configs->port) {
                    tcp_log("%d配置冲突: 端口 %d 已被服务器 %s 占用", tar_config_count, tar_configs->port, tar_configs->bind_ip);
                    tar_configs->port_id = cfg1->port_id;
                    return -1;
                }
            }
    }
    return 0;
}

// 解析配置文件
int tcp_parse_config(const char *filename, PortConfig **configs, int *config_count, int index) {

    FILE *file = fopen(filename, "r");
    if (!file) {
        tcp_log("无法打开配置文件: %s", filename);
        return -1;
    }

    //统计配置段数量
    char line[MAX_CONFIG_LINE_LENGTH];
    int section_count = 0;
    
    while (fgets(line, sizeof(line), file)) {
        if (strlen(line) == 0 || line[0] == '#'|| line[0] == ';') {
            continue;
        }
        if (strstr(line, "[Port ") != NULL) {
            section_count++;
        }
    }
    
    if (section_count == 0) {
        tcp_log("配置文件中未找到有效的端口配置");
        fclose(file);
        return -1;
    }
    
    // 分配内存
    *config_count = section_count;
    printf("----section_count: %d---\r\n", section_count);
    *configs = (PortConfig *)calloc(section_count, sizeof(PortConfig));
    if (!*configs) {
        tcp_log("内存分配失败");
        fclose(file);
        return -1;
    }
    
    // 重新解析文件
    rewind(file);
    int current_index = -1;
    
    while (fgets(line, sizeof(line), file)) {
        // 移除换行符
        line[strcspn(line, "\n")] = 0;
        
        // 跳过空行和注释
        if (strlen(line) == 0 || line[0] == '#'|| line[0] == ';') {
            continue;
        }
        
        // 处理配置段
        int port;
        if (sscanf(line, "[Port %d]", &port) == 1) {
            tcp_log("\r\n\n[Port %d] ", port);
            current_index++;
            if (current_index >= section_count) {
                tcp_log("警告: 超过初始端口计数，忽略额外配置");
                continue;
            }
            
            (*configs)[current_index].has_conflict = 0;
            (*configs)[current_index].port = port;
            (*configs)[current_index].is_server = 1;
            (*configs)[current_index].port_id = current_index;
            (*configs)[current_index].timeout = TIMEOUT_DEFAULT;
            (*configs)[current_index].max_conn = 8;//
            (*configs)[current_index].net_port = NETMODE_TCP;
            (*configs)[current_index].conn.fd = -1;
            (*configs)[current_index].conn.state = SOCKET_STATE_DISCONNECTED;
            (*configs)[current_index].exception = nullptr;
            (*configs)[current_index].net_server =  nullptr;
            (*configs)[current_index].proc_head_index =  DE_HEAD_PROC;

            (*configs)[current_index].map_entry_id = END_INDEX; // or 
            (*configs)[current_index].dev_id = END_FLAG; // or 

            strcpy((*configs)[current_index].bind_ip, "0.0.0.0"); // 默认绑定所有接口
            pthread_mutex_init(&(*configs)[current_index].lock, NULL);

            // (*configs)[0].exception = new network::Exception();
            continue;
        }
        
        // 处理配置项
        if (current_index >= 0 && current_index < section_count) {
            char key[32], value[64];
            if (sscanf(line, "%[^=]=%s", key, value) == 2) {
                PortConfig *cfg = &(*configs)[current_index];
                // tcp_log("key %-15s ", key);

                if (strstr(key, "mode") != NULL) {
                    cfg->is_server = (strstr(value, "client") == NULL);
                    tcp_log("is_server %-15s ", value);
                } else if (strstr(key, "bind_ip") != NULL) {
                    strncpy(cfg->bind_ip, value, sizeof(cfg->bind_ip)-1);
                    tcp_log("bind_ip %-15s ", value);
                }else if (strstr(key, "remote_ip") != NULL) {
                    strncpy(cfg->remote_ip, value, sizeof(cfg->remote_ip)-1);
                    tcp_log("remote_ip %-15s ", value);
                } else if (strstr(key, "remote_port") != NULL) {
                    cfg->remote_port = atoi(value);
                    tcp_log("remote_port %-15d ", cfg->remote_port);
                } else if (strstr(key, "receive_timeout") != NULL) {
                    cfg->timeout = atoi(value);
                    tcp_log("timeout %-15d ", cfg->timeout);
                } else if (strstr(key, "max_connections") != NULL) {
                    cfg->max_conn = atoi(value);
                    tcp_log("max_conn %-15d ", cfg->max_conn);
                }else if (strstr(key, "map_entry_id") != NULL) {
                    if(atoi(value)<MAP_ENTRY_NUM)
                        cfg->map_entry_id = atoi(value);
                    else
                        tcp_log("error: set map_entry_id, this map_entry_id is null !!!");
                    tcp_log("map_entry_id %-15d ", cfg->map_entry_id);
                }else if (strstr(key, "dev_id") != NULL) {
                    cfg->dev_id = strtoul(value, NULL, 0);
                    tcp_log("dev_id 0x%-12x ", cfg->dev_id);
                }else if (strstr(key, "proc_head_index") != NULL) {
                    if(atoi(value)<(PTOTOCOL_NUM+1))
                        cfg->proc_head_index = atoi(value);
                    else
                        tcp_log("error: set proc_head_index, this proc_head_index is null !!!");
                    tcp_log("proc_head_index 0x%-15d ", cfg->proc_head_index);
                } else if (strstr(key, "net_port") != NULL) {
                    if (strstr(value, "udp") != NULL) {
                        cfg->net_port = NETMODE_UDP;
                    } else {
                        cfg->net_port = NETMODE_TCP; // 默认TCP
                    }
                    tcp_log("net_port %-15s ", value);

                }               
            }

        }
    }
    // tcp_log("###服务器启动，监听端口 %s:%d\r\n",(*configs)[0].bind_ip, (*configs)[0].port);

    fclose(file);
    return 0;
}

// 创建服务器套接字
int tcp_create_server(PortConfig *cfg) {

    tcp_log("创建TCP服务器套接字...");
    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(cfg->port);

      // 绑定到指定IP或所有接口
    if (strcmp(cfg->bind_ip, "0.0.0.0") == 0) {
        server_addr.sin_addr.s_addr = INADDR_ANY;
    } else {
        server_addr.sin_addr.s_addr = inet_addr(cfg->bind_ip);
        if (server_addr.sin_addr.s_addr == INADDR_NONE) {
            tcp_log("无效的绑定IP地址: %s", cfg->bind_ip);
            return -1;
        }
    }

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) {
        tcp_log("创建TCP套接字失败 (ip: %s ,端口 %d): %s", inet_ntoa(server_addr.sin_addr), cfg->port, strerror(errno));
        return -1;
    }

    int reuse = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
    
    if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
        tcp_log("绑定失败 (ip: %s ,端口 %d): %s", inet_ntoa(server_addr.sin_addr), cfg->port, strerror(errno));
        close(server_fd);
        return -1;
    }

    if (listen(server_fd, 1) == -1) { // 只接受一个连接
        tcp_log("监听失败 (ip: %s ,端口 %d): %s", inet_ntoa(server_addr.sin_addr),  cfg->port, strerror(errno));
        close(server_fd);
        return -1;
    }

    // 更新连接信息
    pthread_mutex_lock(&cfg->lock);
    cfg->listen_fd = server_fd;  // 保存监听套接字
    cfg->conn.fd = -1;
    cfg->conn.state = SOCKET_STATE_LISTENING;
    cfg->conn.port = cfg->port;
    cfg->conn.timeout = cfg->timeout;
    cfg->conn.last_activity = time(NULL);
    tcp_log("TCP服务器启动, 监听端口 %s:%d (fd=%d)", inet_ntoa(server_addr.sin_addr), cfg->port, server_fd);
    pthread_mutex_unlock(&cfg->lock);

    return server_fd;
}

// 创建客户端连接
int tcp_create_client(PortConfig *cfg) {
    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(cfg->remote_port);
    server_addr.sin_addr.s_addr = inet_addr(cfg->remote_ip);
    
    int client_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (client_fd == -1) {
        tcp_log("创建TCP套接字失败 (目标 %s:%d): %s", 
                cfg->remote_ip, cfg->remote_port, strerror(errno));
        return -1;
    }
    
    // 设置非阻塞
    int flags = fcntl(client_fd, F_GETFL, 0);
    fcntl(client_fd, F_SETFL, flags | O_NONBLOCK);

    // unsigned long ul = 1;
    // ioctl(client_fd, FIONBIO, &ul);
    
    int rc = connect(client_fd, (struct sockaddr *)&server_addr, sizeof(server_addr));
    
    // 更新连接信息
    pthread_mutex_lock(&cfg->lock);
    cfg->conn.fd = client_fd;
    // if(rc == 0){ cfg->conn.state = SOCKET_STATE_CONNECTED;}
    // else if(errno == EINPROGRESS){ cfg->conn.state = SOCKET_STATE_CONNECTING;}
    // else
    // { 
    //     close(client_fd);
    //     cfg->conn.fd = -1;
    //     cfg->conn.state = SOCKET_STATE_DISCONNECTED;
    //     tcp_log("连接失败 %s:%d (端口 %d, fd=%d)", 
    //         cfg->remote_ip, cfg->remote_port, cfg->port, client_fd);
    // }
    cfg->conn.state = (rc == 0) ? SOCKET_STATE_CONNECTED : SOCKET_STATE_CONNECTING;
    cfg->conn.port = cfg->port;
    cfg->conn.addr = server_addr;
    cfg->conn.timeout = cfg->timeout;
    cfg->conn.last_activity = time(NULL);
    
    if (cfg->conn.state == SOCKET_STATE_CONNECTED) {
        tcp_log("已连接到 %s:%d (端口 %d, fd=%d)", 
                cfg->remote_ip, cfg->remote_port, cfg->port, client_fd);
    } else {
        tcp_log("正在连接 %s:%d (端口 %d, fd=%d)", 
                cfg->remote_ip, cfg->remote_port, cfg->port, client_fd);
    }
    pthread_mutex_unlock(&cfg->lock);
    
    return client_fd;
}


// 检查连接状态
int tcp_is_alive(int fd) {
    if (fd == -1) return 0;

    struct tcp_info info;
    socklen_t len = sizeof(info);
    if(getsockopt(fd, IPPROTO_TCP, TCP_INFO, &info, &len)==0)
    {
        return (info.tcpi_state == TCP_ESTABLISHED);
    }
    return 0;
}

// 接收数据
int tcp_recv(int fd, void *buffer, int size) {
    return recv(fd, buffer, size, 0);
}

// 发送数据
int tcp_send(int fd, const void *buffer, int size) {
    return send(fd, buffer, size, 0);
}

// 设置超时
void tcp_set_timeout(int fd, int recv_timeout, int send_timeout) {
    struct timeval tv;
    
    // 接收超时
    tv.tv_sec = recv_timeout / 1000;
    tv.tv_usec = (recv_timeout % 1000) * 1000;
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    
    // 发送超时
    tv.tv_sec = send_timeout / 1000;
    tv.tv_usec = (send_timeout % 1000) * 1000;
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
}

// 设置Keepalive
int tcp_set_keepalive(int fd, int idle, int interval, int count) {
    int optval = 1;
    if (setsockopt(fd, SOL_SOCKET, SO_KEEPALIVE, &optval, sizeof(optval))) {
        return -1;
    }
    
    optval = idle;
    if (setsockopt(fd, IPPROTO_TCP, TCP_KEEPIDLE, &optval, sizeof(optval))) {
        return -1;
    }
    
    optval = interval;
    if (setsockopt(fd, IPPROTO_TCP, TCP_KEEPINTVL, &optval, sizeof(optval))) {
        return -1;
    }
    
    optval = count;
    if (setsockopt(fd, IPPROTO_TCP, TCP_KEEPCNT, &optval, sizeof(optval))) {
        return -1;
    }
    
    return 0;
}

int find_portconfig(TcpManager *manager, int dev_id, int port_group)
{
    int i = 0;
    while(manager->port_index[port_group][i] != -1)
    {
        // printf("i = %d\r\n", i);
        if(i >= MAX_PORT_NUM)
        {
            break;
        }
        if(manager->configs[manager->port_index[port_group][i]].dev_id == dev_id)
        return manager->port_index[port_group][i];
        i++;
    }

    return -1;
}

// 接受客户端连接
int tcp_accept_connection(PortConfig *cfg) {
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);
    
    int client_fd = accept(cfg->listen_fd, (struct sockaddr *)&client_addr, &addr_len);
    if (client_fd < 0) {
        if (errno != EAGAIN && errno != EWOULDBLOCK) {
            tcp_log("接受连接失败 (端口 %d): %s", cfg->port, strerror(errno));
        }
        return -1;
    }
    
    // 设置非阻塞模式
    fcntl(client_fd, F_SETFL, O_NONBLOCK);
    
    // 更新连接信息
    pthread_mutex_lock(&cfg->lock);
    close(cfg->conn.fd); // 关闭监听套接字
    cfg->conn.fd = client_fd;
    cfg->conn.state = SOCKET_STATE_CONNECTED;
    cfg->conn.addr = client_addr;
    cfg->conn.last_activity = time(NULL);
    pthread_mutex_unlock(&cfg->lock);
    
    tcp_log("新TCP客户端连接: %s:%d (端口 %d, fd=%d)", 
            inet_ntoa(client_addr.sin_addr), 
            ntohs(client_addr.sin_port), 
            cfg->port, client_fd);
    
    return client_fd;
}

// 服务器线程
void *tcp_server_thread(void *arg)
{
    PthreadArgType_t *pthreadArg = (PthreadArgType_t *)arg;
    PortConfig *cfg = pthreadArg->portConfig;
    network::NetServer *netServer = pthreadArg->netServer;

    printf("TCP服务器线程启动 (端口 %s:%d) ...\n", cfg->bind_ip, cfg->port);

    char *common_buffer = (char*)malloc(BUFFER_SIZE);
    if (!common_buffer) return NULL;

    /* 设置对应netServer网络参数 */
    netServer->SetNetSocketDeviceParam(network::NetSocketDeviceParamType_t {
        .fd = cfg->conn.fd
    });

    while (cfg->manager->running) {

        pthread_mutex_lock(&cfg->lock);
        SocketState current_state = cfg->conn.state;
        int current_fd = cfg->conn.fd;
        int listen_fd  = cfg->listen_fd;
        pthread_mutex_unlock(&cfg->lock);

        // ========== LISTEN / DISCONNECTED：等待连接 ==========
        if (current_state == SOCKET_STATE_LISTENING || current_state == SOCKET_STATE_DISCONNECTED) {
            fd_set readfds;
            FD_ZERO(&readfds);
            FD_SET(listen_fd, &readfds);

            struct timeval tv = {1, 0};
            int activity = select(listen_fd + 1, &readfds, NULL, NULL, &tv);

            if (activity > 0 && FD_ISSET(listen_fd, &readfds)) {
                tcp_accept_connection(cfg);

                /* 设置对应netServer网络参数 */
                netServer->SetNetSocketDeviceParam(network::NetSocketDeviceParamType_t {
                    .fd = cfg->conn.fd
                });
            }

            usleep(10000);
            continue;
        }

        // ========== CONNECTED：转发队列 + 接收上位机 ==========
        if (current_state == SOCKET_STATE_CONNECTED && current_fd != -1) {

            // ---------- 出口：把设备遥测(入队到上位机dev_id)转发给上位机 ----------
            // 说明：设备客户端线程会 push(cfg->dev_id=上位机dev_id, data, len)
            DeviceMsg out;
            while (DeviceMsgQueue::GetInstance()->try_pop(cfg->dev_id, out)) {
                int out_len = (int)out.payload.size();
                if (out_len > 0) {
                    if (tcp_send_all(current_fd,
                                    (char*)out.payload.data(),
                                    out_len) < 0) {
                        tcp_log("转发给上位机失败 (fd=%d)", current_fd);
                        break;
                    }
                }
            }


            // ---------- 入口：接收上位机下发 ----------
            fd_set readfds;
            FD_ZERO(&readfds);
            FD_SET(current_fd, &readfds);

            struct timeval tv = {0, 100000}; // 100ms
            int activity = select(current_fd + 1, &readfds, NULL, NULL, &tv);

            if (activity > 0 && FD_ISSET(current_fd, &readfds)) {

                char recv_head[BUFFER_SIZE + 1];
                int head_need = cfg->head_len; 

                // 先读头（建议 cfg->head_len=8，508 头）
                int r1 = (head_need < 0)
                       ? tcp_recv(current_fd, recv_head, sizeof(recv_head) - 1)
                       : tcp_recv(current_fd, recv_head, head_need);
                tcp_log("tcp_recv head: %d bytes", r1);
                if (r1 > 0) {
                    int body_need = 0;
                    int head_ret = (cfg->proc_head_index >= 0 && cfg->proc_head_index <= PTOTOCOL_NUM)
                                 ? Frame_head_proc_[cfg->proc_head_index](recv_head, r1, &body_need)
                                 : Frame_head_proc_[0](recv_head, r1, &body_need);

                    if (head_ret > 0 && body_need >= 0 && head_need > 0) {
                        // 拼整帧到 common_buffer
                        char* msg = common_buffer;
                        memcpy(msg, recv_head, head_need);               

                        int r2 = tcp_recv(current_fd, msg + head_need, body_need);
                        if (r2 > 0) {
                            int total = head_need + r2;

                            int ok = (cfg->proc_head_index >= 0 && cfg->proc_head_index <= PTOTOCOL_NUM)
                                   ? Frame_vaild_proc_[cfg->proc_head_index](msg, total, *cfg)
                                   : Frame_vaild_proc_[0](msg, total, *cfg);

                            if (ok < 0) {
                                tcp_log("上位机帧解析失败，丢弃 (port=%d fd=%d)", cfg->port, current_fd);
                            }
                        } else {
                            tcp_log("上位机断开/读body失败 (port=%d fd=%d)", cfg->port, current_fd);
                            pthread_mutex_lock(&cfg->lock);
                            close(current_fd);
                            cfg->conn.fd = -1;
                            cfg->conn.state = SOCKET_STATE_DISCONNECTED;
                            pthread_mutex_unlock(&cfg->lock);
                        }
                    } else if (head_ret < 0) {
                        tcp_log("上位机帧头解析失败，断开 (port=%d fd=%d)", cfg->port, current_fd);
                        pthread_mutex_lock(&cfg->lock);
                        close(current_fd);
                        cfg->conn.fd = -1;
                        cfg->conn.state = SOCKET_STATE_DISCONNECTED;
                        pthread_mutex_unlock(&cfg->lock);
                    }
                } else if (r1 == 0) {
                    tcp_log("上位机断开连接 (port=%d fd=%d)", cfg->port, current_fd);
                    pthread_mutex_lock(&cfg->lock);
                    close(current_fd);
                    cfg->conn.fd = -1;
                    cfg->conn.state = SOCKET_STATE_DISCONNECTED;
                    pthread_mutex_unlock(&cfg->lock);
                } else if (errno != EAGAIN && errno != EWOULDBLOCK) {
                    tcp_log("上位机接收错误 (port=%d fd=%d): %s", cfg->port, current_fd, strerror(errno));
                    pthread_mutex_lock(&cfg->lock);
                    close(current_fd);
                    cfg->conn.fd = -1;
                    cfg->conn.state = SOCKET_STATE_DISCONNECTED;
                    pthread_mutex_unlock(&cfg->lock);
                }

                pthread_mutex_lock(&cfg->lock);
                cfg->conn.last_activity = time(NULL);
                pthread_mutex_unlock(&cfg->lock);
            }

            // 建议：你原来的“心跳包/文本回复”全部关掉，否则污染二进制协议
            // 建议：tcp_is_alive 可保留，但不要每轮都 close/recreate 太激进
        }

        usleep(10000);
    }

    free(common_buffer);
    return NULL;
}


// 客户端线程
void *tcp_client_thread(void *arg)
{
    PthreadArgType_t *pthreadArg = (PthreadArgType_t *)arg;
    PortConfig *cfg = pthreadArg->portConfig;
    network::NetServer *netServer = pthreadArg->netServer;

    printf("TCP客户端线程启动 (连接 %s:%d 本地port=%d dev=0x%x) ...\n",
           cfg->remote_ip, cfg->remote_port, cfg->port, cfg->dev_id);

    char *common_buffer = (char*)malloc(BUFFER_SIZE);
    if (!common_buffer) return NULL;

    // 上位机 dev_id：目前先写死 0x50，后面你可以从配置里读
    const uint32_t USER_DEV_ID = 0x50;

    /* 设置对应netServer网络参数 */
    netServer->SetNetSocketDeviceParam(network::NetSocketDeviceParamType_t {
        .fd = cfg->conn.fd
    });

    while (cfg->manager->running) {

        pthread_mutex_lock(&cfg->lock);
        SocketState current_state = cfg->conn.state;
        int current_fd = cfg->conn.fd;
        pthread_mutex_unlock(&cfg->lock);

        /*------------------- 1. 处理重连 -------------------*/
        if (current_state == SOCKET_STATE_DISCONNECTED || current_fd == -1) {
            tcp_create_client(cfg);

            /* 设置对应netServer网络参数 */
            netServer->SetNetSocketDeviceParam(network::NetSocketDeviceParamType_t {
                .fd = cfg->conn.fd
            });

            sleep(1);
            continue;
        }

        if (current_state == SOCKET_STATE_CONNECTING) {
            int error = 0;
            socklen_t len = sizeof(error);
            if (getsockopt(current_fd, SOL_SOCKET, SO_ERROR, &error, &len) == 0 && error == 0) {
                pthread_mutex_lock(&cfg->lock);
                cfg->conn.state = SOCKET_STATE_CONNECTED;
                pthread_mutex_unlock(&cfg->lock);
                tcp_log("设备连接成功 %s:%d (fd=%d dev=0x%x)",
                        cfg->remote_ip, cfg->remote_port, current_fd, cfg->dev_id);
            } else {
                tcp_log("设备连接失败 %s:%d (fd=%d): %s",
                        cfg->remote_ip, cfg->remote_port, current_fd, strerror(error));
                pthread_mutex_lock(&cfg->lock);
                close(current_fd);
                cfg->conn.fd = -1;
                cfg->conn.state = SOCKET_STATE_DISCONNECTED;
                pthread_mutex_unlock(&cfg->lock);
                sleep(1);
                continue;
            }
        }

        if (cfg->conn.state == SOCKET_STATE_CONNECTED && current_fd != -1) {

            /*------------------- 2. 入口：从队列取上位机给本设备的消息 -------------------
             * 这里 in.payload 里面是“上位机发给本设备”的原始帧。
             * 有些需要解析后重组发送，有些可以原样透传。
             * 解析逻辑放在各协议的 Frame_vaild_proc_X 里面。
             */
            DeviceMsg in;
            while (DeviceMsgQueue::GetInstance()->try_pop(cfg->dev_id, in)) {
                int in_len = (int)in.payload.size();
                if (in_len <= 0) {
                    continue;
                }

                char *in_buf = (char*)in.payload.data();

                // 交给协议解析函数：里面可以决定是直接 tcp_send_all 透传，
                // 还是根据内容重新组包再发。
                int ok = (cfg->proc_head_index >= 0 && cfg->proc_head_index <= PTOTOCOL_NUM)
                         ? Frame_vaild_proc_[cfg->proc_head_index](in_buf, in_len, *cfg)
                         : Frame_vaild_proc_[0](in_buf, in_len, *cfg);

                (void)ok; // 暂时不用返回值，你后面可以按需要处理
            }

            /*------------------- 3. 接收设备遥测 -------------------*/
            fd_set readfds;
            FD_ZERO(&readfds);
            FD_SET(current_fd, &readfds);

            struct timeval tv = {0, 100000}; // 100ms
            int activity = select(current_fd + 1, &readfds, NULL, NULL, &tv);

            if (activity > 0 && FD_ISSET(current_fd, &readfds)) {

                // === 3.1 先按协议读“帧头 + 计数 + 长度”共 5 字节 ===
                // 帧格式：
                // [0-1] 帧头 0xEBA0
                // [2-3] 指令帧计数
                // [4]   指令长度(除帧头外的所有字段长度)
                const int header_len = 5;
                char header[header_len];

                int r1 = tcp_recv(current_fd, header, header_len);
                if (r1 > 0 && r1 < header_len) {
                    // 短包 / 粘拆包情况你后面如果要严格处理，可以做个环形缓冲。
                    // 先简单处理：认为出错，关闭重连。
                    tcp_log("设备遥测: 头长度不足(%d/%d)，断开 dev=0x%x fd=%d",
                            r1, header_len, cfg->dev_id, current_fd);
                    pthread_mutex_lock(&cfg->lock);
                    close(current_fd);
                    cfg->conn.fd = -1;
                    cfg->conn.state = SOCKET_STATE_DISCONNECTED;
                    pthread_mutex_unlock(&cfg->lock);
                    goto next_loop;
                }

                if (r1 > 0) {
                    // === 3.2 解析帧头和长度 ===
                    uint8_t h0 = (uint8_t)header[0];
                    uint8_t h1 = (uint8_t)header[1];
                    uint16_t magic = ((uint16_t)h0 << 8) | h1;

                    if (magic != 0xEBA0) {
                        tcp_log("设备遥测: 帧头错误(0x%02X%02X)，丢弃 dev=0x%x",
                                h0, h1, cfg->dev_id);
                        // 简单丢弃这一包，不关连接
                        goto update_activity;
                    }

                    uint8_t data_len = (uint8_t)header[4];
                    int total_len = 2 + (int)data_len; // 总长度 = 帧头2字节 + 指令长度

                    if (total_len > BUFFER_SIZE) {
                        tcp_log("设备遥测: 帧过长 total_len=%d, 丢弃 dev=0x%x",
                                total_len, cfg->dev_id);
                        goto update_activity;
                    }

                    // === 3.3 把头拷到缓冲区，再读剩余数据 ===
                    char *msg = common_buffer;
                    memcpy(msg, header, header_len);

                    int remain = total_len - header_len;
                    int r2 = 0;
                    if (remain > 0) {
                        r2 = tcp_recv(current_fd, msg + header_len, remain);
                        if (r2 <= 0) {
                            tcp_log("设备遥测: 读 body 失败 remain=%d dev=0x%x fd=%d",
                                    remain, cfg->dev_id, current_fd);
                            pthread_mutex_lock(&cfg->lock);
                            close(current_fd);
                            cfg->conn.fd = -1;
                            cfg->conn.state = SOCKET_STATE_DISCONNECTED;
                            pthread_mutex_unlock(&cfg->lock);
                            goto next_loop;
                        }
                        if (r2 < remain) {
                            tcp_log("设备遥测: body 长度不足(%d/%d)，丢弃 dev=0x%x",
                                    r2, remain, cfg->dev_id);
                            goto update_activity;
                        }
                    }

                    int total = header_len + r2;  // 实际总长度（正常情况下等于 total_len）

                    // === 3.4 简单校验和（按文档：字节累加）===
                    // 一般做法：从 [2] 指令帧计数 到 最后一个字节(校验和前) 累加，然后比对最后一字节
                    if (total >= 7) { // 至少得有：头2 + 计数2 + 长度1 + ID1 + cmdID2 + 校验1
                        uint8_t sum = 0;
                        for (int i = 2; i < total - 1; ++i) { // 不含帧头 & 校验和
                            sum += (uint8_t)msg[i];
                        }
                        uint8_t cs = (uint8_t)msg[total - 1];
                        if (sum != cs) {
                            tcp_log("设备遥测: 校验和错误 sum=0x%02X cs=0x%02X dev=0x%x",
                                    sum, cs, cfg->dev_id);
                            // 看你需求，这里我只是打印，不强制丢弃
                        }
                    }

                    // === 3.5 可选：本地解析（命中 map_entry -> ProcMessage）===
                    int ok = (cfg->proc_head_index >= 0 && cfg->proc_head_index <= PTOTOCOL_NUM)
                             ? Frame_vaild_proc_[cfg->proc_head_index](msg, total, *cfg)
                             : Frame_vaild_proc_[0](msg, total, *cfg);
                    (void)ok;

                    // === 3.6 把整帧转发给上位机：push 到 USER_DEV_ID 的队列 ===
                    {
                        DeviceMsg out;
                        out.payload.assign(
                            (uint8_t*)msg,
                            (uint8_t*)msg + total
                        );
                        out.len = total;
                        DeviceMsgQueue::GetInstance()->push(USER_DEV_ID, out);
                    }
                }
                else if (r1 == 0) {
                    tcp_log("设备断开连接 dev=0x%x fd=%d", cfg->dev_id, current_fd);
                    pthread_mutex_lock(&cfg->lock);
                    close(current_fd);
                    cfg->conn.fd = -1;
                    cfg->conn.state = SOCKET_STATE_DISCONNECTED;
                    pthread_mutex_unlock(&cfg->lock);
                    goto next_loop;
                }
                else if (errno != EAGAIN && errno != EWOULDBLOCK) {
                    tcp_log("设备接收错误 dev=0x%x fd=%d: %s",
                            cfg->dev_id, current_fd, strerror(errno));
                    pthread_mutex_lock(&cfg->lock);
                    close(current_fd);
                    cfg->conn.fd = -1;
                    cfg->conn.state = SOCKET_STATE_DISCONNECTED;
                    pthread_mutex_unlock(&cfg->lock);
                    goto next_loop;
                }

update_activity:
                pthread_mutex_lock(&cfg->lock);
                cfg->conn.last_activity = time(NULL);
                pthread_mutex_unlock(&cfg->lock);
            }
        }

next_loop:
        usleep(10000);
    }

    free(common_buffer);
    return NULL;
}


////////////////////////////////////////////////////////
// 创建UDP服务器
int udp_create_server(PortConfig *cfg) {
    tcp_log("创建UDP服务器套接字...");
    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(cfg->port);

    // 绑定到指定IP或所有接口
    if (strcmp(cfg->bind_ip, "0.0.0.0") == 0) {
        server_addr.sin_addr.s_addr = INADDR_ANY;
    } else {
        server_addr.sin_addr.s_addr = inet_addr(cfg->bind_ip);
        if (server_addr.sin_addr.s_addr == INADDR_NONE) {
            tcp_log("无效的绑定IP地址: %s", cfg->bind_ip);
            return -1;
        }
    }

    int udp_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (udp_fd == -1) {
        tcp_log("创建UDP套接字失败 (ip: %s ,端口 %d): %s", 
                inet_ntoa(server_addr.sin_addr), cfg->port, strerror(errno));
        return -1;
    }

    int reuse = 1;
    setsockopt(udp_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));
    // 设置接收缓冲区大小
    int recv_buf_size = 1024 * 1024; // 1MB//////////////////////
    setsockopt(udp_fd, SOL_SOCKET, SO_RCVBUF, &recv_buf_size, sizeof(recv_buf_size));

    if (bind(udp_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
        tcp_log("UDP绑定失败 (ip: %s ,端口 %d): %s", 
                inet_ntoa(server_addr.sin_addr), cfg->port, strerror(errno));
        close(udp_fd);
        return -1;
    }

    // 设置非阻塞模式
    fcntl(udp_fd, F_SETFL, O_NONBLOCK);

    // 更新连接信息
    pthread_mutex_lock(&cfg->lock);
    cfg->conn.fd = udp_fd;
    cfg->conn.state = SOCKET_STATE_CONNECTED; // UDP服务器直接进入连接状态
    cfg->conn.port = cfg->port;
    cfg->conn.timeout = cfg->timeout;
    cfg->conn.last_activity = time(NULL);
    pthread_mutex_unlock(&cfg->lock);

    tcp_log("UDP服务器启动, 监听端口 %s:%d (fd=%d)", 
            inet_ntoa(server_addr.sin_addr), cfg->port, udp_fd);
    return udp_fd;
}

// 创建UDP客户端
int udp_create_client(PortConfig *cfg) {
    int udp_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (udp_fd == -1) {
        tcp_log("创建UDP客户端套接字失败 (端口 %d): %s", cfg->port, strerror(errno));
        return -1;
    }

    // 设置发送缓冲区大小
    int send_buf_size = 1024 * 1024; // 1MB
    setsockopt(udp_fd, SOL_SOCKET, SO_SNDBUF, &send_buf_size, sizeof(send_buf_size));
    
    // 设置非阻塞模式
    fcntl(udp_fd, F_SETFL, O_NONBLOCK);

    // 设置目标地址
    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(cfg->remote_port);
    server_addr.sin_addr.s_addr = inet_addr(cfg->remote_ip);

    // 更新连接信息
    pthread_mutex_lock(&cfg->lock);
    cfg->conn.fd = udp_fd;
    cfg->conn.state = SOCKET_STATE_CONNECTED; // UDP客户端直接进入连接状态
    cfg->conn.port = cfg->port;
    cfg->conn.addr = server_addr; // 保存目标地址
    cfg->conn.timeout = cfg->timeout;
    cfg->conn.last_activity = time(NULL);
    pthread_mutex_unlock(&cfg->lock);

    tcp_log("UDP客户端启动, 本地端口 %d, 目标 %s:%d (fd=%d)", 
            cfg->port, cfg->remote_ip, cfg->remote_port, udp_fd);
    return udp_fd;
}

// UDP接收数据
int udp_recvfrom(int fd, void *buffer, int size, struct sockaddr_in *src_addr) {
    socklen_t addr_len = sizeof(struct sockaddr_in);
    return recvfrom(fd, buffer, size, 0, (struct sockaddr *)src_addr, &addr_len);
}

// UDP发送数据
int udp_sendto(int fd, const void *buffer, int size, const struct sockaddr_in *dest_addr) {
    return sendto(fd, buffer, size, 0, (const struct sockaddr *)dest_addr, sizeof(struct sockaddr_in));
}

// UDP服务器线程
void *udp_server_thread(void *arg) {
    PthreadArgType_t *pthreadArg = (PthreadArgType_t *)arg;
    PortConfig *cfg = pthreadArg->portConfig;
    network::NetServer *netServer = pthreadArg->netServer;

    time_t last_heartbeat = 0;
    printf("UDP服务器线程启动 (端口 %s:%d) ...\n", cfg->bind_ip, cfg->port);
    struct sockaddr_in client_addr;
    char * common_buffer = (char*)malloc(BUFFER_SIZE);

    /* 设置对应netServer网络参数 */
    netServer->SetNetSocketDeviceParam(network::NetSocketDeviceParamType_t {
        .fd = cfg->conn.fd
    });

    while (cfg->manager->running) {
        pthread_mutex_lock(&cfg->lock);
        int current_fd = cfg->conn.fd;
        pthread_mutex_unlock(&cfg->lock);
        int resp_head_len = 0, resp_data = 0, resp_head_val = 0;

        if (current_fd == -1) {
            tcp_log("UDP服务器套接字无效, 尝试重新创建 (端口 %d)", cfg->port);
            pthread_mutex_lock(&cfg->lock);
            if (udp_create_server(cfg) < 0) {
                tcp_log("重新创建UDP服务器失败 (端口 %d)", cfg->port);
            }
            pthread_mutex_unlock(&cfg->lock);

            /* 设置对应netServer网络参数 */
            netServer->SetNetSocketDeviceParam(network::NetSocketDeviceParamType_t {
                .fd = cfg->conn.fd
            });

            sleep(1);
            continue;
        }

        // 接收数据
        char recv_buf[BUFFER_SIZE+1];
        // int received = (cfg->head_len<0)?udp_recvfrom(current_fd, recv_buf, sizeof(recv_buf)-1, &client_addr):\
        //     udp_recvfrom(current_fd, recv_buf, sizeof(char)*cfg->head_len, &client_addr);

        int received = udp_recvfrom(current_fd, recv_buf, sizeof(recv_buf)-1, &client_addr);
        
        if (received > 0) {
            recv_buf[received] = '\0';
            tcp_log("UDP服务器收到数据 from %s:%d: %s (端口 %s:%d, fd=%d) len: %d", 
                    inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port),
                    recv_buf, cfg->bind_ip, cfg->port, current_fd, received);
            
            /* 帧头的处理 0数据正常不用process处理, 1数据正常且process处理,-1数据头解析不正常*/
            resp_head_val = (cfg->proc_head_index>=0 && cfg->proc_head_index<=PTOTOCOL_NUM)?Frame_head_proc_[cfg->proc_head_index](recv_buf, received, &resp_head_len):Frame_head_proc_[0](recv_buf, received, &resp_head_len);
            tcp_log("resp_head_val: %d, resp_head_len: %d", resp_head_val, resp_head_len);
            if((-1>=resp_head_val) || (resp_head_len<0))
            {
                tcp_log("UDP服务器帧头解析错误 (端口 %s:%d, fd=%d): %s", 
                        cfg->bind_ip, cfg->port, current_fd, strerror(errno));                
            }
            else if(0 == resp_head_val)
            {
                /* Frame_vaild_proc(recv_buf, received); */
            }
            #if 0
            else if((resp_head_val>0) && (resp_head_len>=0))
            {
                char * msg = common_buffer;
                if(cfg->head_len>=0)
                    received = udp_recvfrom(current_fd, (void *)(msg+cfg->head_len), sizeof(char)*resp_head_len, &client_addr);

                if(received>=0) { 
                    memcpy(msg, &recv_buf, sizeof(char)*cfg->head_len);//注意resp_head_len<0的可能性
                    resp_head_val = Frame_vaild_proc_(msg, received,*cfg);

                    tcp_log("UDP服务器收到数据: %s (端口 %s:%d, fd=%d) len: %d", msg, cfg->bind_ip, cfg->port, current_fd, received);
                }
                else if((received < 0) || (-1 == resp_head_val)){
                    tcp_log("UDP服务器接收错误 (端口 %s:%d, fd=%d): %s", 
                        cfg->bind_ip, cfg->port, current_fd, strerror(errno));
  
                }
            }
            #else
            else if((resp_head_val>0) && (resp_head_len>=0))
            {
                char * msg = common_buffer;
                if((cfg->head_len>=0) && ((received-cfg->head_len)>=resp_head_len)/*  && (resp_head_len>=0) */)
                { 
                    memcpy(msg, &recv_buf, sizeof(char)*received);//注意resp_head_len<0的可能性
                    resp_head_val = (cfg->proc_head_index>=0 && cfg->proc_head_index<=PTOTOCOL_NUM)?Frame_vaild_proc_[cfg->proc_head_index](msg, received, *cfg):Frame_vaild_proc_[0](msg, received, *cfg);
                    tcp_log("UDP服务器收到数据: %s (端口 %s:%d, fd=%d) len: %d", msg, cfg->bind_ip, cfg->port, current_fd, received);
                    if(-1 == resp_head_val){
                        tcp_log("UDP服务器接收错误 (端口 %s:%d, fd=%d): %s", 
                            cfg->bind_ip, cfg->port, current_fd, strerror(errno));
                    }
                }
                else{
                    tcp_log("UDP服务器接收错误 (端口 %s:%d, fd=%d): %s", 
                        cfg->bind_ip, cfg->port, current_fd, strerror(errno));
  
                }
            }
            #endif
            // 更新最后活动时间
            pthread_mutex_lock(&cfg->lock);
            cfg->conn.last_activity = time(NULL);
            pthread_mutex_unlock(&cfg->lock);
            
            // 发送响应
            // const char *response = "UDP服务器响应";
            // udp_sendto(current_fd, response, strlen(response), &client_addr);
        } else if (received < 0) {
            if (errno != EAGAIN && errno != EWOULDBLOCK) {
                tcp_log("UDP服务器接收错误 (端口 %s:%d, fd=%d): %s", 
                        cfg->bind_ip, cfg->port, current_fd, strerror(errno));
            }
        }
        usleep(10000); // 10ms
    }

    if (common_buffer) {
        free(common_buffer);
        common_buffer = NULL;
    } 
    return NULL;
}

// UDP客户端线程
void *udp_client_thread(void *arg) {
    PthreadArgType_t *pthreadArg = (PthreadArgType_t *)arg;
    PortConfig *cfg = pthreadArg->portConfig;
    network::NetServer *netServer = pthreadArg->netServer;

    printf("UDP客户端线程启动 (端口 %d -> %s:%d) ...\n", 
           cfg->port, cfg->remote_ip, cfg->remote_port);
    
    time_t last_message_time = 0;
    int message_count = 0;
    char * common_buffer = (char*)malloc(BUFFER_SIZE);

    /* 设置对应netServer网络参数 */
    netServer->SetNetSocketDeviceParam(network::NetSocketDeviceParamType_t {
        .fd = cfg->conn.fd
    });

    while (cfg->manager->running) {
        pthread_mutex_lock(&cfg->lock);
        int current_fd = cfg->conn.fd;
        struct sockaddr_in server_addr = cfg->conn.addr;
        pthread_mutex_unlock(&cfg->lock);
        // printf("udp client...%d\r\n", current_fd);

        if (current_fd == -1) {
            tcp_log("UDP客户端套接字无效, 尝试重新创建 (端口 %d)", cfg->port);
            pthread_mutex_lock(&cfg->lock);
            if (udp_create_client(cfg) < 0) {
                tcp_log("重新创建UDP客户端失败 (端口 %d)", cfg->port);
            }
            pthread_mutex_unlock(&cfg->lock);

            /* 设置对应netServer网络参数 */
            netServer->SetNetSocketDeviceParam(network::NetSocketDeviceParamType_t {
                .fd = cfg->conn.fd
            });

            sleep(1);
            continue;
        }

        // 接收数据
        char recv_buf[BUFFER_SIZE+1];
        struct sockaddr_in src_addr;
        int resp_head_len = 0, resp_data = 0, resp_head_val = 0;

        int received = udp_recvfrom(current_fd, recv_buf, sizeof(recv_buf)-1, &src_addr);
        // int received = (cfg->head_len<0)?udp_recvfrom(current_fd, recv_buf, sizeof(recv_buf)-1, &src_addr):\
        //     udp_recvfrom(current_fd, recv_buf, sizeof(char)*cfg->head_len, &src_addr);

        if (received > 0) {
            recv_buf[received] = '\0';
            tcp_log("UDP客户端收到数据 from %s:%d: %s (本地端口 %d, fd=%d) len: %d", 
                    inet_ntoa(src_addr.sin_addr), ntohs(src_addr.sin_port),
                    recv_buf, cfg->port, current_fd, received);
             /* 帧头的处理 0数据正常不用process处理, 1数据正常且process处理,-1数据头解析不正常*/
            resp_head_val = (cfg->proc_head_index>=0 && cfg->proc_head_index<=PTOTOCOL_NUM)?Frame_head_proc_[cfg->proc_head_index](recv_buf, received, &resp_head_len):Frame_head_proc_[0](recv_buf, received, &resp_head_len);
            tcp_log("resp_head_val: %d, resp_head_len: %d", resp_head_val, resp_head_len);
            if((-1>=resp_head_val) || (resp_head_len<0))
            {
                tcp_log("UDP客户端接收错误 (端口 %d, fd=%d): %s", cfg->port, current_fd, strerror(errno));
            }
            else if(0 == resp_head_val)
            {
                /* Frame_vaild_proc(recv_buf, received); */
            }
            #if 0
            else if((resp_head_val>0) && (resp_head_len>=0))
            {
                char * msg = common_buffer;
                if(cfg->head_len>=0)
                    received = udp_recvfrom(current_fd, (void *)(msg+cfg->head_len), sizeof(char)*resp_head_len, &src_addr);

                if(received>0) { 
                    memcpy(msg, &recv_buf, sizeof(char)*cfg->head_len);//注意resp_head_len<0的可能性
                    resp_head_val = Frame_vaild_proc_(msg, received,*cfg);

                    tcp_log("UDP客户端收到数据: %s (端口 %s:%d, fd=%d) len: %d", msg, cfg->bind_ip, cfg->port, current_fd, received);
                }
                else if((received < 0) || (-1 == resp_head_val)){
                    tcp_log("UDP客户端接收错误 (端口 %d, fd=%d): %s", cfg->port, current_fd, strerror(errno));
                }
            }
            #else
            else if((resp_head_val>0) && (resp_head_len>=0))
            {
                char * msg = common_buffer;
                if((cfg->head_len>=0) && ((received-cfg->head_len)>=resp_head_len)/*  && (resp_head_len>=0) */)
                { 
                    memcpy(msg, &recv_buf, sizeof(char)*received);//注意resp_head_len<0的可能性
                    resp_head_val = (cfg->proc_head_index>=0 && cfg->proc_head_index<=PTOTOCOL_NUM)?Frame_vaild_proc_[cfg->proc_head_index](msg, received, *cfg):Frame_vaild_proc_[0](msg, received, *cfg);
                    tcp_log("UDP客户端收到数据: %s (端口 %s:%d, fd=%d) len: %d", msg, cfg->bind_ip, cfg->port, current_fd, received);
                    if(-1 == resp_head_val){
                        tcp_log("UDP客户端接收错误 (端口 %d, fd=%d): %s", \
                            cfg->port, current_fd, strerror(errno));
                    }
                }
                else{
                    tcp_log("UDP客户端接收错误 (端口 %d, fd=%d): %s", \
                        cfg->port, current_fd, strerror(errno));
                }
            }
            #endif
            // 更新最后活动时间
            pthread_mutex_lock(&cfg->lock);
            cfg->conn.last_activity = time(NULL);
            pthread_mutex_unlock(&cfg->lock);
        } else if (received < 0) {
            if (errno != EAGAIN && errno != EWOULDBLOCK) {
                tcp_log("UDP客户端接收错误 (端口 %d, fd=%d): %s", cfg->port, current_fd, strerror(errno));
            }
        }
        
        // 定期发送消息（每3秒）
        time_t now = time(NULL);
        if (now - last_message_time >= 3) {
            char message[BUFFER_SIZE];
            snprintf(message, sizeof(message), "UDP client #%d (port %d->%s:%d id %d)", 
                     ++message_count, cfg->port, cfg->remote_ip, cfg->remote_port, cfg->port_id);
            
            if (udp_sendto(current_fd, message, strlen(message), &server_addr) > 0) {
                last_message_time = now;
                tcp_log("UDP客户端发送消息: %s", message);
            }
        }
        
        usleep(10000); // 10ms
    }

    if (common_buffer) {
        free(common_buffer);
        common_buffer = NULL;
    } 
    return NULL;
}
////////////////////////////////////////////////////////
// 初始化TCP管理器
// int tcp_manager_init(TcpManager *manager, const char *config_file) {
// 后续后三个参数可以改为对应的数组元素, 其大小为相应的port成员的大小
// 实现每个port都有不同的帧头长度、帧头处理函数、帧数据处理函数
// 初始化函数需要优化, 固定的分组模式、server与event的初始化
// int tcp_manager_init(TcpManager *manager, const char *config_file, network::NetServer* server, int head_len[PTOTOCOL_NUM], int (*frame_head_proc[PTOTOCOL_NUM])(char *, int, int *), int (*frame_vaild_proc[PTOTOCOL_NUM])(char *, int, PortConfig))
int tcp_manager_init(TcpManager *manager, const char *config_file, network::NetServer* server, int index, HeadProtocol head_proc_t)
{
    // printf("[508] head_proc: 0x%lx vaild_proc: 0x%lx \r\n",\
    //     &Request_508_head_proc, &Request_508_vaild_proc);
    // printf("[req] head_proc: 0x%lx vaild_proc: 0x%lx \r\n",\
    //     &Request_head_proc, &Request_vaild_proc);
    // printf("[pos] head_proc: 0x%lx vaild_proc: 0x%lx \r\n\n",\
    //     &POS_head_proc, &POS_vaild_proc);


        // printf("[%d]len: %d head_proc: 0x%lx vaild_proc: 0x%lx \r\n",\
        //     i, head_proc_t[i].len, head_proc_t[i].Frame_head_proc_, head_proc_t[i].Frame_vaild_proc_);

    if(head_proc_t.Frame_head_proc_ != NULL)
    {
        Frame_head_proc_[index] = head_proc_t.Frame_head_proc_;
    }
    if(head_proc_t.Frame_vaild_proc_!= NULL)
    {
        Frame_vaild_proc_[index] = head_proc_t.Frame_vaild_proc_;
    }

    int data_port_cnt = 0;
    int event_port_cnt = 0;
    int cmd_port_cnt = 0;
    //register_all_protocols();
    network::Exception *exception_tmp = nullptr;

    memset(manager, 0, sizeof(TcpManager));
    manager->running = 1;
    manager->net_server = server; //如果后面测试server出现竞争抢占，那就每个port单独实例化一个server
    // memset(manager->port_index, -1, sizeof(manager->port_index));    
    
    // 解析配置文件
    if (tcp_parse_config(config_file, &manager->configs, &manager->config_count, index) != 0) {
        tcp_log("使用默认配置");
        
        // 默认配置
        manager->config_count = 2;
        manager->configs = (PortConfig *)calloc(2, sizeof(PortConfig));
        
        // 服务器配置
        manager->configs[0].port = 8080;
        manager->configs[0].is_server = 1;
        strcpy(manager->configs[0].bind_ip, "0.0.0.0");
        manager->configs[0].timeout = 5000;
        manager->configs[0].conn.fd = -1;
        manager->configs[0].head_len = -1;
        manager->configs[0].proc_head_index = DE_HEAD_PROC;//
        manager->configs[0].conn.state = SOCKET_STATE_DISCONNECTED;
        pthread_mutex_init(&manager->configs[0].lock, NULL);
        
        // 客户端配置
        manager->configs[1].port = 8081;
        manager->configs[1].is_server = 0;
        strcpy(manager->configs[1].remote_ip, "127.0.0.1");
        manager->configs[1].remote_port = 8080;
        manager->configs[1].timeout = 5000;
        manager->configs[1].conn.fd = -1;
        manager->configs[1].head_len = -1;
        manager->configs[1].proc_head_index = DE_HEAD_PROC;//
        manager->configs[1].conn.state = SOCKET_STATE_DISCONNECTED;
        pthread_mutex_init(&manager->configs[1].lock, NULL);
    }
    
    int cfg_exception_id[MAX_PORT_NUM + 1] = {-1};
    int cfg_exception_cnt = 0;

     for (int i = 0; i < manager->config_count; i++) {
        PortConfig *cfg1 = &manager->configs[i];
        cfg1->head_len = (/* (head_len!=NULL)&& */(head_proc_t.len>0))?head_proc_t.len:-1;
         /*port分组配置*/
        if(cfg1->port == EVENT_PORT && cfg1->dev_id == RADIO_FLAG)//
        {
            cfg_exception_id[cfg_exception_cnt] = cfg1->port_id;
            cfg_exception_cnt++;
        }
        /*****************************************/ 
        
        if (!cfg1->is_server) continue; // 只检查服务器配置

        for (int j = i + 1; j < manager->config_count; j++) {
            PortConfig *cfg2 = &manager->configs[j];
            if (!cfg2->is_server) continue;

            if (strcmp(cfg1->bind_ip, cfg2->bind_ip) == 0 && cfg1->port == cfg2->port) {
                tcp_log("全局配置冲突: 端口 %d 已被服务器 %s 占用", cfg1->port, cfg1->bind_ip);
                // 可以选择标记冲突配置或退出初始化
                cfg2->has_conflict = 1; // 标记冲突配置
                cfg2->port_id = cfg1->port_id;
                // 或者直接返回错误: return -1;
            }
        }
    }
    /* 
    事件通道端口初始化事件类
     */

    for(int i = 0; i < cfg_exception_cnt; i++)
    {
        if((&manager->configs[cfg_exception_id[i]])->has_conflict != 1)
            exception_tmp = new network::Exception(&manager->configs[cfg_exception_id[i]]);
    }
    // 创建套接字并启动线程
    for (int i = 0; i < manager->config_count; i++) {
        PortConfig *cfg = &manager->configs[i];
        
        if (cfg->map_entry_id != index) continue;

        if(cfg->has_conflict == 1 && cfg->net_port == NETMODE_TCP)
        continue;
        /* 可以添加port分组 */

        cfg->listen_fd = -1;
        cfg->exception = exception_tmp;
        cfg->manager = manager;
        cfg->proc_head_index = index;
#if 1
        if(cfg->port == EVENT_PORT && cfg->dev_id == RADIO_FLAG)
        {
            radio_event_port_id = cfg->port_id;
        }

        if (cfg->port == DATA_PORT)
        {
            manager->port_index[DATA_INDEX][data_port_cnt] = cfg->port_id;
            data_port_cnt++;
        }
        else if(cfg->port == CMD_PORT)
        {
            manager->port_index[CMD_INDEX][cmd_port_cnt] = cfg->port_id;
            cmd_port_cnt++;
        }
        else if(cfg->port == EVENT_PORT)
        {
            manager->port_index[EVENT_INDEX][event_port_cnt] = cfg->port_id;
            event_port_cnt++;
        }
#endif
        /* ******************************************** */
        /* 组合下arg参数 */
        PthreadArgType_t pthreadArg {
            .portConfig = cfg,
            .netServer = manager->net_server
        };

        if (cfg->is_server) {
            if ((cfg->net_port?udp_create_server(cfg):tcp_create_server(cfg)) >= 0) {
                cfg->net_port?pthread_create(&cfg->thread_id, NULL, udp_server_thread, &pthreadArg):pthread_create(&cfg->thread_id, NULL, tcp_server_thread, &pthreadArg);
                cfg->net_server = server;
               /*  switch(cfg->net_port)
                {
                    case:  NETMODE_TCP              
                        pthread_create(&cfg->thread_id, NULL, tcp_server_thread, cfg);
                        break;
                    case: NETMODE_UDP
                        pthread_create(&cfg->thread_id, NULL, tcp_server_thread, cfg);
                        break;
                    default:
                        break;
                } */
            }
        } else {
            if ((cfg->net_port?udp_create_client(cfg):tcp_create_client(cfg)) >= 0) {
                cfg->net_port?pthread_create(&cfg->thread_id, NULL, udp_client_thread, &pthreadArg):pthread_create(&cfg->thread_id, NULL, tcp_client_thread, &pthreadArg);
                // pthread_create(&cfg->thread_id, NULL, tcp_client_thread, cfg);
                cfg->net_server = server;
            }
        }
    }
    
    return 0;
}

// 安全关闭TCP连接
void safe_tcp_close(TcpManager* manager) {
    if (!manager) return;
    
    // 标记管理器停止
    manager->running = false;
    
    // 关闭所有连接
    for (int i = 0; i < manager->config_count; ++i) {
        PortConfig* cfg = &manager->configs[i];
        pthread_mutex_lock(&cfg->lock);
        
        if (cfg->conn.fd != -1) {
            printf("关闭端口 %d  的连接 (fd = %d) .\r\n", cfg->port, cfg->conn.fd);
            close(cfg->conn.fd);
            cfg->conn.fd = -1;
            cfg->conn.state = SOCKET_STATE_DISCONNECTED;
        }
        
        pthread_mutex_unlock(&cfg->lock);
    }
}

// 关闭TCP管理器
void tcp_manager_close(TcpManager *manager) {
    manager->running = 0;
    // 等待所有线程结束
    for (int i = 0; i < manager->config_count; i++) {
        PortConfig *cfg = &manager->configs[i];
        printf("close_tcp...\r\n");
        pthread_join(cfg->thread_id, NULL);
        printf("##关闭port %d \r\n", i);

        // 关闭连接
        if (cfg->conn.fd != -1) {
            /* 可以添加其他cfg的成员的销毁 */
            close(cfg->conn.fd);
            cfg->conn.fd = -1;
            cfg->conn.state = SOCKET_STATE_DISCONNECTED;
        }
        if (cfg->listen_fd != -1) {
            close(cfg->listen_fd);
        }
        // 销毁互斥锁
        pthread_mutex_destroy(&cfg->lock);
    }
    
    // 释放配置数组
    free(manager->configs);
}

// 配置文件内容
const char *config_file_content = 
    "# TCP通信配置文件\n"
    "# 服务端配置\n"
    "[Port 8080]\n"
    "mode = server\n"
    "timeout = 5000\n\n"
    "# 客户端配置\n"
    "[Port 8081]\n"
    "mode = client\n"
    "remote_ip = 127.0.0.1\n"
    "remote_port = 8080\n"
    "timeout = 3000\n";

// 创建配置文件
void create_config_file(const char *filename) {
    FILE *file = fopen(filename, "w");
    if (file) {
        fputs(config_file_content, file);
        fclose(file);
        tcp_log("配置文件已创建: %s", filename);
    } else {
        tcp_log("无法创建配置文件: %s", filename);
    }
}

