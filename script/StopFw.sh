
PROCESS_NAME="prj_508_ctrl"


if pgrep -f "$PROCESS_NAME" > /dev/null; then
    echo "Info : The $PROCESS_NAME is exist, now stop!"
else
    echo "Info : The $PROCESS_NAME is stopped, don't need stop!"
    exit 0
fi

# 尝试正常终止
killall -INT $PROCESS_NAME

sleep 5

if pgrep -f "$PROCESS_NAME"; then
    echo "Warning : can't normal stop process $PROCESS_NAME, Force Stop!"
    killall -9 $PROCESS_NAME 
fi

# 检查是否还有残留
if ps | grep -q "$PROCESS_NAME" | grep -v grep; then
    echo "Error : can't stop process $PROCESS_NAME"
    echo "Error : Still running processes:"
    ps | grep "$PROCESS_NAME" | grep -v grep
    exit 1
else
    echo "Info : $PROCESS_NAME is stopped"
    exit 0
fi