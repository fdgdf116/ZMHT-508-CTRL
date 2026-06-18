#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <string.h>
#include <time.h>
#include <fcntl.h> 
#include <sys/stat.h>
#include <errno.h>
#include <string>
#include <fstream>
#include "json.hpp"

using json = nlohmann::json;

#if 1
    #define FWLOG_INFO(format, ...)     fprintf(stdout, "[INFO] %s:%d " format "\n", __func__, __LINE__, ##__VA_ARGS__)
    #define FWLOG_WARN(format, ...)     fprintf(stdout, "[WARN] %s:%d " format "\n", __func__, __LINE__, ##__VA_ARGS__)
    #define FWLOG_ERROR(format, ...)    fprintf(stdout, "[ERROR] %s:%d " format "\n", __func__, __LINE__, ##__VA_ARGS__)
    #define FWLOG_DEBUG(format, ...)    fprintf(stdout, "[DEBUG] %s:%d " format "\n", __func__, __LINE__, ##__VA_ARGS__)
#else
    /**
     * @todo 日志方式记录
     */

#endif

#define DAEMON_CONFIG_FILE_PATH                 "/run/media/mmcblk1p1/master_ctrl/app/config/DaemonConfig/DaemonConfig.json" /**< 守护进程配置文件路径 */


/**
 * @brief 守护进程配置信息
 */
typedef struct DaemonConfigType_t {
    std::string AppProcessPath;                         /**< APP进程路径信息 */
    uint32_t AppCheckAliveTimeout;                      /**< APP存活检测超时时间,单位秒 */
    uint32_t AppContinousRestartSleepTime;              /**< APP连续重启失败休眠时间 */
    uint32_t AppContinousRestartMaxCnt;                 /**< APP连续重启最大次数 */
} DaemonConfigType_t;


static pid_t child_pid = -1;
static DaemonConfigType_t config_info = {};

/**
 * @brief 信号处理函数
 * @param [in] sig: 信号ID
 */
void signal_handler(int sig) 
{
    if (sig == SIGCHLD) {
        int status;
        pid_t pid = waitpid(-1, &status, WNOHANG);
        if (pid == child_pid) {
            FWLOG_WARN("The child process crashed, preparing to restart!");
            child_pid = -1;
        }
    } else if (sig == SIGTERM || sig == SIGINT) {
        FWLOG_INFO("Received termination signal, exiting...");
        if (child_pid > 0) {
            kill(child_pid, SIGTERM);
            waitpid(child_pid, NULL, 0);
        }
        exit(0);
    }
}

/**
 * @brief 守护进程化,将程序脱离终端守护进程化
 */
void Daemonization(void)
{
    // pid_t pid = fork();
    // if (pid < 0) exit(1);
    // if (pid > 0) exit(0);
    
    // setsid();
    // signal(SIGCHLD, SIG_IGN);
    
    // pid = fork();
    // if (pid < 0) exit(1);
    // if (pid > 0) exit(0);
    
    // chdir("/");
    // close(STDIN_FILENO);
    // close(STDOUT_FILENO);
    // close(STDERR_FILENO);
    // open("/dev/null", O_RDWR);
    // dup(0);
    // dup(0);
    // umask(0);
    
    signal(SIGCHLD, signal_handler);
    signal(SIGTERM, signal_handler);
    signal(SIGINT, signal_handler);
}

/**
 * @brief 启动目标进程
 * @param [in] cmd: 启动命令
 * @return int, 失败 < 0, 成功 子进程pid
 */
int StartTargetProcess(const char *cmd) 
{
    pid_t pid = fork();
    if (pid < 0) {
        FWLOG_ERROR("The %s target process fork failed!");
        return -1;
    }
    if (pid == 0) {
        setsid();
        
        const char *args[4];
        args[0] = "/bin/sh";
        args[1] = "-c";
        args[2] = cmd;
        args[3] = NULL;
        
        execvp(args[0], (char *const *)args);
        exit(1);
    }
    return pid;
}

/**
 * @brief 进程存活检测
 * @param [in] pid: 子进程PID
 * @return int
 * @retval 1 进程存活
 * @retval 0 进程不存在或pid无效
 */
int IsProcessAlive(pid_t pid) 
{
    if (pid <= 0) return 0;
    return (kill(pid, 0) == 0);
}

/**
 * @brief 获取守护进程配置信息
 * @param [in] configPath: 配置文件路径
 * @param [out] config: 存放获取的配置信息
 * @return int
 * @retval 0:成功 -1:失败
 */
int GetDaemonConfigInfo(const char* configPath, DaemonConfigType_t &config)
{
    int ret = 0;

    std::ifstream file(configPath);
    json json;
    
    try {

        do {
            if (!file.is_open()) {
                FWLOG_ERROR("Cannot open daemon config file:%s", configPath);
                ret = -1;
                break;
            }

            file >> json;

            config.AppProcessPath               = json["AppProcessPath"];
            config.AppCheckAliveTimeout         = json["AppCheckAliveTimeout"];
            config.AppContinousRestartSleepTime = json["AppContinousRestartSleepTime"];
            config.AppContinousRestartMaxCnt    = json["AppContinousRestartMaxCnt"];

            FWLOG_INFO("Get Daemon config info:");
            FWLOG_INFO("AppProcessPath:%s", config.AppProcessPath.c_str());
            FWLOG_INFO("AppCheckAliveTimeout:%d", config.AppCheckAliveTimeout);
            FWLOG_INFO("AppContinousRestartSleepTime:%d", config.AppContinousRestartSleepTime);
            FWLOG_INFO("AppContinousRestartMaxCnt:%d", config.AppContinousRestartMaxCnt);

        } while (0);

    } catch(const std::exception& e) {
        FWLOG_ERROR("Nlohmann::json: parse %s json file failed, throw exception %s", configPath, e.what());
        ret = -1;
    }

    if (file.is_open()) {
        file.close();
    }

    return ret;
}



int main(int argc, char *argv[])
{

    int restart_count = 0;

    if (GetDaemonConfigInfo(DAEMON_CONFIG_FILE_PATH, config_info) < 0) {
        FWLOG_ERROR("Get daemon config failed!");
        return 1;
    }

    FWLOG_INFO("Daemon process starting...");
    Daemonization();
    FWLOG_INFO("Daemonization success!");

    child_pid = StartTargetProcess(config_info.AppProcessPath.c_str());
    if (child_pid < 0) {
        FWLOG_ERROR("The target process start failed!");
        return 1;
    }

    FWLOG_INFO("The %s target process start success!", config_info.AppProcessPath.c_str());

    while (1) {
        int remaining = sleep(config_info.AppCheckAliveTimeout);
        if (remaining > 0) {
            // 如果被其他信号中断，继续睡眠剩余时间
            FWLOG_DEBUG("Sleep interrupted, continue sleeping %d seconds", remaining);
            // 不立即重启，而是继续睡满剩余时间
            while (remaining > 0) {
                remaining = sleep(remaining);
            }
        }
        
        if (!IsProcessAlive(child_pid)) {
            FWLOG_WARN("Target process detected to have exited, restarting now...");
            child_pid = StartTargetProcess(config_info.AppProcessPath.c_str());
            if (child_pid > 0) {
                FWLOG_INFO("Restart success, new child pid:%d", child_pid);
                restart_count = 0;
            } else {
                FWLOG_ERROR("Restart failed!");
                restart_count++;
            }
        }

        if (restart_count > config_info.AppContinousRestartMaxCnt) {
            FWLOG_ERROR("Failed to restart %d times in a row, entering sleep for %d seconds", config_info.AppContinousRestartMaxCnt, config_info.AppContinousRestartSleepTime);
            restart_count = 0;
            sleep(config_info.AppContinousRestartSleepTime);
        }

    }
    
    return 0;
}