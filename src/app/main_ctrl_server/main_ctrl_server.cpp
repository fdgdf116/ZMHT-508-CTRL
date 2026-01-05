/**
 * @file    main_ctrl_server.cpp
 * @brief   主控程序应用层入口文件
 * @author  JiePenfei
 * @copyright 
 */

#include "main_ctrl_server.hpp"
#include "work_manager.hpp"

/**
 * @brief 构造函数
 */
MainCtrlServer::MainCtrlServer() : isQuite_(false)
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
    int ret = FW_SUCCESS;
    
    do {

        /* 设备始化 */
        ret = MainCtrlCreateDevice(DEVICE_COMM, UPPER_COMM_TYPE_NAME, this->commDeviceUpper_);
        if (ret != FW_SUCCESS) {
            FWLOG_WARN("Main ctrl create %s failed!", UPPER_COMM_TYPE_NAME);
        }

        ret = MainCtrlCreateDevice(DEVICE_COMPUTE, AI_BOARD_TYPE_NAME, this->computeDeviceAI_);
        if (ret != FW_SUCCESS) {
            FWLOG_WARN("Main ctrl create %s failed!", AI_BOARD_TYPE_NAME);
        }

        ret = MainCtrlCreateDevice(DEVICE_COMPUTE, MASTER_CTL_BOARD_TYPE_NAME, this->computeDeviceCtrl_);
        if (ret != FW_SUCCESS) {
            FWLOG_WARN("Main ctrl create %s failed!", MASTER_CTL_BOARD_TYPE_NAME);
        }

        ret = MainCtrlCreateDevice(DEVICE_COMPUTE, INTERFACE_BOARD_TYPE_NAME_ONE, this->computeDeviceInterface1_);
        if (ret != FW_SUCCESS) {
            FWLOG_WARN("Main ctrl create %s failed!", INTERFACE_BOARD_TYPE_NAME_ONE);
        }

        ret = MainCtrlCreateDevice(DEVICE_COMPUTE, INTERFACE_BOARD_TYPE_NAME_TWO, this->computeDeviceInterface2_);
        if (ret != FW_SUCCESS) {
            FWLOG_WARN("Main ctrl create %s failed!", INTERFACE_BOARD_TYPE_NAME_TWO);
        }

        ret = MainCtrlCreateDevice(DEVICE_COMPUTE, INTERFACE_BOARD_TYPE_NAME_THREE, this->computeDeviceInterface3_);
        if (ret != FW_SUCCESS) {
            FWLOG_WARN("Main ctrl create %s failed!", INTERFACE_BOARD_TYPE_NAME_THREE);
        }

        ret = MainCtrlCreateDevice(DEVICE_SENOR, GEOSUN_POS_TYPE_NAME, this->sensorDeviceGeosun_);
        if (ret != FW_SUCCESS) {
            FWLOG_WARN("Main ctrl create %s failed!", GEOSUN_POS_TYPE_NAME);
        }

        ret = MainCtrlCreateDevice(DEVICE_COMPUTE, SAVE_BOARD_TYPE_NAME, this->computeDeviceSave_);
        if (ret != FW_SUCCESS) {
            FWLOG_WARN("Main ctrl create %s failed!", SAVE_BOARD_TYPE_NAME);
        }

        auto workManager = WorkManager::GetInstance();
        if (!workManager) {
            FWLOG_ERROR("MainCtrlServerStart get WorkManager instance failed!");
            ret = FW_ERROR;
            break;
        }

        DeviceSharedPtrParamType_t param {
            .UpperPtr = this->commDeviceUpper_,
            .AiPtr = this->computeDeviceAI_,
            .CtrlPtr = this->computeDeviceCtrl_,
            .InterfacePtr1 = this->computeDeviceInterface1_,
            .InterfacePtr2 = this->computeDeviceInterface2_,
            .InterfacePtr3 = this->computeDeviceInterface3_,
            .SavePtr = this->computeDeviceSave_,
        };

        ret = workManager->ServerStart(param);
        if (ret != FW_SUCCESS) {
            FWLOG_ERROR("MainCtrlServerStart workManager server start failed!");
            ret = FW_ERROR;
            break;
        }

    } while (0);

   
   return FW_SUCCESS;
}


/**
 * @brief 停止主控板服务
 * @return int
 * @retval 参考app_config.h中错误码定义
 */
int MainCtrlServer::MainCtrlServerStop()
{   

    MainCtrlDestoryDevice(DEVICE_COMPUTE, UPPER_COMM_TYPE_NAME, this->commDeviceUpper_);
    MainCtrlDestoryDevice(DEVICE_COMPUTE, AI_BOARD_TYPE_NAME, this->computeDeviceAI_);
    MainCtrlDestoryDevice(DEVICE_COMPUTE, MASTER_CTL_BOARD_TYPE_NAME, this->computeDeviceCtrl_);
    MainCtrlDestoryDevice(DEVICE_COMPUTE, INTERFACE_BOARD_TYPE_NAME_ONE, this->computeDeviceInterface1_);
    MainCtrlDestoryDevice(DEVICE_COMPUTE, INTERFACE_BOARD_TYPE_NAME_TWO, this->computeDeviceInterface2_);
    MainCtrlDestoryDevice(DEVICE_COMPUTE, INTERFACE_BOARD_TYPE_NAME_THREE, this->computeDeviceInterface3_);
    MainCtrlDestoryDevice(DEVICE_SENOR, GEOSUN_POS_TYPE_NAME, this->sensorDeviceGeosun_);
    MainCtrlDestoryDevice(DEVICE_COMPUTE, SAVE_BOARD_TYPE_NAME, this->computeDeviceSave_);

    auto workManager = WorkManager::GetInstance();
    workManager->ServerStop();

    return FW_SUCCESS;
}


/**
 * @brief 主控板服务创建设备
 * @param [in] type: 设备类型
 * @param [in] name: 设备名称
 * @param [out] devicePtr: 设备指针
 * @retval 参考app_config.h中错误码定义
 */
int MainCtrlServer::MainCtrlCreateDevice(DeviceType_e type, std::string name, DeviceSharedPtr &devicePtr)
{
    int ret = FW_SUCCESS;

    do {
        devicePtr = CreateDevice(type, name);
        if (!devicePtr) {
            FWLOG_ERROR("Create %d-%s device failed!", type, name.c_str());
            ret = FW_ERROR;
            break;
        } else {
            ;
        }

        ret = devicePtr->Open();
        if (ret != FW_SUCCESS) {
            FWLOG_ERROR("Open %d-%s compute device failed!", type, name.c_str());
            ret = FW_ERROR;
            break;
        }


        FWLOG_INFO("Find %d-%s Device: %s_%s (%s:%s)", type, name.c_str(), \
                                                        devicePtr->GetManufacturer().c_str(), \
                                                        devicePtr->GetModel().c_str(), \
                                                        devicePtr->GetVersion().c_str(), \
                                                        devicePtr->GetSn().c_str());
    } while (0);

    return ret;
}

/**
 * @brief 主控板服务销毁计算机设备
 * @param [in] type: 设备类型
 * @param [in] name: 设备名称
 * @param [in] devicePtr: 设备指针
 * @retval 参考app_config.h中错误码定义
 */
int MainCtrlServer::MainCtrlDestoryDevice(DeviceType_e type, std::string name, DeviceSharedPtr &devicePtr)
{
    int ret = FW_SUCCESS;

    ret = devicePtr->Close();
    if (ret != FW_SUCCESS) {
        FWLOG_ERROR("Close %d-%s compute device failed!", type, name.c_str());
        ret = FW_ERROR;
    }

    return ret;
}