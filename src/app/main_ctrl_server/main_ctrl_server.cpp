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

}

/**
 * @brief 析构函数
 */
MainCtrlServer::~MainCtrlServer()
{

}


/**
 * @brief 启动主控板服务
 * @return int
 * @retval 参考app_config.h中错误码定义
 */
int MainCtrlServer::MainCtrlServerStart()
{
   MainCtrlCreateComputeDevice(AI_BOARD_TYPE_NAME, this->computeDeviceAI_);
   return FW_SUCCESS;
}


/**
 * @brief 停止主控板服务
 * @return int
 * @retval 参考app_config.h中错误码定义
 */
int MainCtrlServer::MainCtrlServerStop()
{   
    MainCtrlDestoryComputeDevice(AI_BOARD_TYPE_NAME, this->computeDeviceAI_);
    return FW_SUCCESS;
}


/**
 * @brief 主控板服务创建计算机设备
 * @param [in] typeName: 计算机设备类型名称
 * @param [out] ptr: 设备指针
 * @retval 参考app_config.h中错误码定义
 */
int MainCtrlServer::MainCtrlCreateComputeDevice(std::string typeName, ComputeDeviceSharedPtr &devicePtr)
{
    int ret = FW_SUCCESS;

    do {
        devicePtr = CreateComputeDevice(typeName);
        if (!devicePtr) {
            FWLOG_ERROR("Create %s compute device failed!", typeName.c_str());
            ret = FW_ERROR;
            break;
        } else {
            ;
        }

        ret = devicePtr->Open();
        if (ret != FW_SUCCESS) {
            FWLOG_ERROR("Open %s compute device failed!", typeName.c_str());
            ret = FW_ERROR;
            break;
        }


        FWLOG_INFO("Find %s Compute Device: %s_%s (%s:%s)", typeName.c_str(), \
                                                        devicePtr->GetManufacturer().c_str(), \
                                                        devicePtr->GetModel().c_str(), \
                                                        devicePtr->GetVersion().c_str(), \
                                                        devicePtr->GetSn().c_str());
    } while (0);

    return ret;
}

/**
 * @brief 主控板服务销毁计算机设备
 * @param [in] typeName: 计算机设备类型名称
 * @param [in] devicePtr: 设备指针
 * @retval 参考app_config.h中错误码定义
 */
int MainCtrlServer::MainCtrlDestoryComputeDevice(std::string typeName, ComputeDeviceSharedPtr &devicePtr)
{
    int ret = FW_SUCCESS;

    ret = devicePtr->Close();
    if (ret != FW_SUCCESS) {
        FWLOG_ERROR("Close %s compute device failed!", typeName.c_str());
        ret = FW_ERROR;
    }

    return ret;
}