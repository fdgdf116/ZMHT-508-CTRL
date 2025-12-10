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
    PACKET_DIR="packet/${FW_VERSION}/"
    [ -d "$PACKET_DIR" ] && rm -rf "$PACKET_DIR"; mkdir -p "$PACKET_DIR"

    mkdir ${PACKET_DIR}/app 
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
    cmake .. -DFW_VERSION_DEF="${FW_VERSION}" -DCMAKE_RUNTIME_OUTPUT_DIRECTORY="../${PACKET_DIR}/app"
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

    # tar打包
}

# 获取编译信息
GetBuildInfo

# 创建打包目录
MkdirPacket

# 编译
BuildCmake

# 打包
PacketFW
