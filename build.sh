#!/bin/bash

# 获取编译信息
GetBuildInfo()
{
    # 获取Git信息
    if [ -d ".git" ]; then
        # Git分支信息
        GIT_BRANCH=$(git rev-parse --abbrev-ref HEAD 2>/dev/null || echo "Not a git repo")
        
        # Git提交哈希
        GIT_COMMIT_HASH=$(git rev-parse --short HEAD 2>/dev/null || echo "N/A")
    else
        GIT_BRANCH="N/A"
        GIT_COMMIT_HASH="N/A"
    fi

    # 获取日期
    CURRENT_TIME=$(date "+%Y-%m-%d %H:%M:%S")

    # 版本号
    FW_VERSION=$(grep "FW_Version:" packet/version.txt | cut -d':' -f2 | tr -d ' ')
}

# 创建打包目录
MkdirPacket()
{
    PACKET_DIR="packet/app/"
    [ -d "$PACKET_DIR" ] && rm -rf "$PACKET_DIR"; mkdir -p "$PACKET_DIR"

    mkdir ${PACKET_DIR}/bin 
    mkdir ${PACKET_DIR}/lib 
    mkdir ${PACKET_DIR}/config 
    mkdir ${PACKET_DIR}/script 
    mkdir ${PACKET_DIR}/version
}

# CMake编译
BuildCmake()
{
    rm build/* -r
    cd build
    # 传递固件版本
    cmake .. -DFW_VERSION_DEF="${FW_VERSION}" -DCMAKE_RUNTIME_OUTPUT_DIRECTORY="../${PACKET_DIR}/bin"
    make -j8
    cd ..
}

# 固件打包
PacketFW()
{
    echo "FW_Version:${FW_VERSION}"      >> ${PACKET_DIR}/version/version.txt
    echo "Git_Branch:${GIT_BRANCH}"      >> ${PACKET_DIR}/version/version.txt
    echo "Git_Commit:${GIT_COMMIT_HASH}" >> ${PACKET_DIR}/version/version.txt
    echo "Build_date:${CURRENT_TIME}"    >> ${PACKET_DIR}/version/version.txt

    # 其他文件拷贝

    # 拷贝三方库文件
    find extlib/lib \( -name "*.so*" -o -name "*.a" \) -exec cp -P {} "${PACKET_DIR}/lib" \;

    # 拷贝脚本文件
    find script -type f -o -type d | while read item; do
        if [ -d "$item" ]; then
            echo -e "${PACKET_DIR}${item}"
            mkdir -p "${PACKET_DIR}${item}"
        else
            echo -e "${PACKET_DIR}${item}"
            cp "$item" "${PACKET_DIR}${item}"
        fi
    done

    # 拷贝配置文件
    find config -type f -o -type d | while read item; do
        if [ -d "$item" ]; then
            echo -e "${PACKET_DIR}${item}"
            mkdir -p "${PACKET_DIR}${item}"
        else
            echo -e "${PACKET_DIR}${item}"
            cp "$item" "${PACKET_DIR}${item}"
        fi
    done


    # tar打包
    tar -czf "packet/${FW_VERSION}.tar.gz" -C packet  app
}

# 获取编译信息
GetBuildInfo

# 创建打包目录
MkdirPacket

# 编译
BuildCmake

# 打包
PacketFW

echo "============================================"
echo "${FW_VERSION}.tar.gz build success!"
echo "============================================"