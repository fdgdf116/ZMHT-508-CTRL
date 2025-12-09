/**
 * @file    main_ctrl_server.cpp
 * @brief   主控程序应用层入口文件
 * @author  JiePenfei
 * @copyright 
 */

#include "main_ctrl_server.hpp"

/**
 * @brief 构造函数
 */
MainCtrlServer::MainCtrlServer() : isQuite_(true)
{
    //TODO: 后面使用工厂加单例实现创建
    computeDeviceAI = new ComputeDeviceAI();
}

/**
 * @brief 析构函数
 */
MainCtrlServer::~MainCtrlServer()
{
    if (computeDeviceAI) {
        delete computeDeviceAI;
        computeDeviceAI = nullptr;
    }
}


/**
 * @brief 启动主控板服务
 * @return int
 * @retval 参考app_config.h中错误码定义
 */
int MainCtrlServer::MainCtrlServerStart()
{
    // TODO: 调用各个设备连接接口，启动数据的接收

    computeDeviceAI->Open();
    // computeDeviceSave ....
}


/**
 * @brief 停止主控板服务
 * @return int
 * @retval 参考app_config.h中错误码定义
 */
int MainCtrlServer::MainCtrlServerStop()
{
    // TODO: 调用各个设备断开接口，启动数据的接收
    computeDeviceAI->Close();
}