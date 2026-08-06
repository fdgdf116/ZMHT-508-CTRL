
FW_APP_HOME_DIR="/mnt/appfs/part/part_00000/bin/master_ctrl/app"            # APP根目录
FW_BIN_DIR="${FW_APP_HOME_DIR}/bin"         # 执行文件目录
FW_CONF_DIR="${FW_APP_HOME_DIR}/config"     # 配置文件目录
FW_LIB_DIR="${FW_APP_HOME_DIR}/lib"         # 库文件目录
FW_VER_DIR="${FW_APP_HOME_DIR}/version"     # 版本文件目录
FW_SCP_DIR="${FW_APP_HOME_DIR}/script"      # 脚本文件目录

# 环境初始化
EvnInit() 
{
    [ -d ${FW_APP_HOME_DIR} ]   || { echo "ERROR: Firmware app not exist! ${FW_APP_HOME_DIR}"; exit 1; }
    [ -d ${FW_BIN_DIR} ]        || { echo "ERROR: Firmware app/bin not exist!"; exit 1; }
    [ -d ${FW_LIB_DIR} ]        || { echo "ERROR: Firmware app/lib not exist!"; exit 1; }

    # 导出库文件路径
    export LD_LIBRARY_PATH="${FW_LIB_DIR}:$LD_LIBRARY_PATH"

    # 获取执行权限
    chmod u+x ${FW_BIN_DIR}/*

    # 开启网络本地回环
    ip link set lo up

    MMC_DEV="/dev/mmcblk0p2"
    MMC_MNT="/run/media/mmcblk0p2"
    mkdir -p ${MMC_MNT}
    if awk -v dev="${MMC_DEV}" -v mnt="${MMC_MNT}" '$1 == dev && $2 == mnt { found=1 } END { exit !found }' /proc/mounts; then
        echo "${MMC_DEV} already mounted on ${MMC_MNT}, skip"
    else
        mount ${MMC_DEV} ${MMC_MNT}
    fi
}

# 启动固件
StartFW()
{
    # 终止旧程序
    ${FW_SCP_DIR}/StopFW.sh

    ${FW_BIN_DIR}/prj_508_daemon &
}


# 环境初始化
EvnInit

# 启动固件
StartFW




