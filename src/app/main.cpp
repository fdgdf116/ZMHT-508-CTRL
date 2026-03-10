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

/**
 * @brief 主循环活跃打印
 * @note 隔一段时间打印下当前系统时间，用于查看当前进程是否活跃
 * @param [in] activeTimeout: 获取打印超时时间，单位100ms
 */
void MainLoopActivePrint(const int activeTimeout)
{
    static int cnt = 0;

    if (cnt++ > activeTimeout) {

        time_t rawtime;
        struct tm *timeinfo;
        time(&rawtime);
        timeinfo = localtime(&rawtime);

        FWLOG_INFO("[%04d-%02d-%02d %02d:%02d:%02d]", timeinfo->tm_year + 1900, timeinfo->tm_mon + 1, timeinfo->tm_mday,\
                                                        timeinfo->tm_hour, timeinfo->tm_min, timeinfo->tm_sec);
        cnt = 0;
    }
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
        FWLOG_INFO("Arm Software Version : %s", ArmSoftwareVersion);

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

            MainLoopActivePrint(100);

        }

        ret = mainCtrlServer.MainCtrlServerStop();
        if (ret != FW_SUCCESS) {
            FWLOG_ERROR("Main ctrl server stop failed!");
            break;
        }
        

    } while (0);


    return ret;
}