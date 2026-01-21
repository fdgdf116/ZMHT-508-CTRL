
PROCESS_NAME="prj_508_ctrl"


# 中止固件
StopFW()
{
    # 尝试正常终止
    killall -9 $PROCESS_NAME

    # 检查是否还有残留
    if ps | grep -q "$PROCESS_NAME" | grep -v grep; then
        echo "Error : can't stop process $PROCESS_NAME"
        echo "Still running processes:"
        ps | grep "$PROCESS_NAME" | grep -v grep
        exit 1
    else
        echo "Success: $PROCESS_NAME is stopped"
        exit 0
    fi
}



# 中止固件
StopFW
