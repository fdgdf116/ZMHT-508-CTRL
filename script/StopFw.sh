#!/bin/bash

PROCESS_NAME="prj_508_ctrl"


# 按名称匹配进程
MatchingProcess()
{
    # 获取所有匹配的进程ID
    PIDS=$(ps -ef | grep "$PROCESS_NAME" | grep -v grep | awk '{print $2}')

    if [ -z "$PIDS" ]; then
        echo "Cannot find: $PROCESS_NAME process"
        exit 0
    fi
}

# 中止固件
StopFW()
{
    # 尝试正常终止
    for PID in $PIDS; do
        kill -9 $PID
        sleep 2
    done

    # 检查是否还有残留
    REMAINING_PIDS=$(ps -ef | grep "$PROCESS_NAME" | grep -v grep | awk '{print $2}')

    if [ -n "$REMAINING_PIDS" ]; then
        for PID in $REMAINING_PIDS; do
            kill -9 $PID
        done
    fi
}


# 按名称匹配进程
MatchingProcess()

# 中止固件
StopFW()
