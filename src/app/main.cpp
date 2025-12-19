#include <iostream>
#include <unistd.h>
#include <thread>
#include <chrono>
#include <atomic>
#include <csignal>

#include "app_config.h"


#include "main_ctrl_server.hpp"


std::atomic<bool> g_shutdown(false);    /**< 原子变量控制程序退出 */

/**
 * @brief 信号处理函数
 * @param [in] sig: 接收到的信号编号
 */
void SignalHandler(int sig) 
{
    g_shutdown.store(true);
    FWLOG_INFO("Recv %d signal, Preparing to exit...", sig);
}


int main(int argc, char *argv[])
{
    int ret = FW_SUCCESS; 
    
    do {

#if FW_LOG_ZLOG_ENABLE
        /* 日志初始化 */
        auto fwLog = FWLog::GetInstance();
        if (!fwLog) {
            fprintf(stderr, "FWLog GetInstance failed!\r\n");
            ret = FW_ERROR;
            break; 
        }

        if (!fwLog->FWLogInit()) {
            fprintf(stderr, "FWLog FWLogInit failed!\r\n");
            ret = FW_ERROR;
            break; 
        }
#endif  
        FWLOG_INFO("Arm Software Version : %s \n", ArmSoftwareVersion);

        struct sigaction sa;
        sa.sa_handler = SignalHandler;
        sigemptyset(&sa.sa_mask);
        sa.sa_flags = SA_RESTART;
        
        /* 处理常见终止信号 */
        if (sigaction(SIGINT, &sa, NULL) == -1 || sigaction(SIGTERM, &sa, NULL) == -1) {
            FWLOG_ERROR("Register signal failed:%s", strerror(errno));
            ret = FW_ERROR;
            break;
        }
        
        /* 忽略管道破裂信号，避免程序崩溃 */
        signal(SIGPIPE, SIG_IGN);

        MainCtrlServer mainCtrlServer;
        ret = mainCtrlServer.MainCtrlServerStart();
        if (ret != FW_SUCCESS) {
            FWLOG_ERROR("Main ctrl server start failed!");
            break;
        }

        while (!mainCtrlServer.GetIsQuite() && !g_shutdown.load()) {

            /* 使用短睡眠减少CPU占用，同时保证响应速度 */
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }

        ret = mainCtrlServer.MainCtrlServerStop();
        if (ret != FW_SUCCESS) {
            FWLOG_ERROR("Main ctrl server stop failed!");
            break;
        }
        

    } while (0);


    return ret;
}