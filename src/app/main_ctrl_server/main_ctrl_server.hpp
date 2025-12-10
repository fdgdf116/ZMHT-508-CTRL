/**
 * @file    main_ctrl_server.hpp
 * @brief   主控程序应用层入口文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#ifndef MAIN_CTRL_SERVER_HPP_
#define MAIN_CTRL_SERVER_HPP_

#include "compute_device.hpp"
#include "app_config.h"


class MainCtrlServer
{
public:
    /**
     * @brief 构造函数
     */
    MainCtrlServer();

    /**
     * @brief 析构函数
     */
    ~MainCtrlServer();

    /**
     * @brief 启动主控板服务
     * @return int
     * @retval 参考app_config.h中错误码定义
     */
    int MainCtrlServerStart();


    /**
     * @brief 停止主控板服务
     * @return int
     * @retval 参考app_config.h中错误码定义
     */
    int MainCtrlServerStop();

    /**
     * @brief 获取服务退出标志
     * @return bool, true:退出, false:不退出
     */
    bool GetIsQuite() { return isQuite_; };

private:
    /**
     * @brief 主控板服务创建计算机设备
     * @param [in] typeName: 计算机设备类型名称
     * @param [out] devicePtr: 设备指针
     * @retval 参考app_config.h中错误码定义
     */
    int MainCtrlCreateComputeDevice(std::string typeName, ComputeDeviceSharedPtr &devicePtr);

    /**
     * @brief 主控板服务销毁计算机设备
     * @param [in] typeName: 计算机设备类型名称
     * @param [in] devicePtr: 设备指针
     * @retval 参考app_config.h中错误码定义
     */
    int MainCtrlDestoryComputeDevice(std::string typeName, ComputeDeviceSharedPtr &devicePtr);

private:
    bool isQuite_;                                  /**< 服务退出标志 */
    ComputeDeviceSharedPtr computeDeviceAI_;        /**< AI板设备指针 */
};


#endif