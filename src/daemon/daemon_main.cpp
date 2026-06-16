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


#define APP_COMMAND_STR_LEN_MAX                 (256)   /**< APP命令字符串最大长度 */

#define APP_CHECK_TIMEOUT                       (10)    /**< APP检测超时时间,单位秒 */
#define APP_CONTINOUS_RESTART_SLEEP_TIME        (60)    /**< APP连续重启失败休眠时间 */

#define APP_CONTINOUS_RESTART_MAX_CNT           (5)     /**< APP连续重启最大次数 */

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


static pid_t child_pid = -1;
static char target_cmd[APP_COMMAND_STR_LEN_MAX] = {0};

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
    pid_t pid = fork();
    if (pid < 0) exit(1);
    if (pid > 0) exit(0);
    
    setsid();
    signal(SIGCHLD, SIG_IGN);
    
    pid = fork();
    if (pid < 0) exit(1);
    if (pid > 0) exit(0);
    
    chdir("/");
    close(STDIN_FILENO);
    close(STDOUT_FILENO);
    close(STDERR_FILENO);
    open("/dev/null", O_RDWR);
    dup(0);
    dup(0);
    umask(0);
    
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



int main(int argc, char *argv[])
{

    int restart_count = 0;

    if (argc < 2) {
        FWLOG_ERROR("Usage: %s <command>");
        return 1;
    }

    strncpy(target_cmd, argv[1], APP_COMMAND_STR_LEN_MAX - 1);
    target_cmd[APP_COMMAND_STR_LEN_MAX - 1] = '\0';


    FWLOG_INFO("Daemon process starting...");
    Daemonization();
    FWLOG_INFO("Daemonization success!");

    child_pid = StartTargetProcess(target_cmd);
    if (child_pid < 0) {
        FWLOG_ERROR("The target process start failed!");
        return 1;
    }

    FWLOG_INFO("The %s target process start success!");

    while (1) {
        int remaining = sleep(APP_CHECK_TIMEOUT);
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
            child_pid = StartTargetProcess(target_cmd);
            if (child_pid > 0) {
                FWLOG_INFO("Restart success, new child pid:%d", child_pid);
                restart_count = 0;
            } else {
                FWLOG_ERROR("Restart failed!");
                restart_count++;
            }
        }

        if (restart_count > APP_CONTINOUS_RESTART_MAX_CNT) {
            FWLOG_ERROR("Failed to restart %d times in a row, entering sleep for %d seconds", APP_CONTINOUS_RESTART_MAX_CNT, APP_CONTINOUS_RESTART_SLEEP_TIME);
            restart_count = 0;
            sleep(APP_CONTINOUS_RESTART_SLEEP_TIME);
        }

    }
    
    return 0;
}