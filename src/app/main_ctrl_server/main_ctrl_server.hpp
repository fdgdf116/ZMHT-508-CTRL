/**
 * @file    main_ctrl_server.hpp
 * @brief   主控程序应用层入口文件
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */

#ifndef MAIN_CTRL_SERVER_HPP_
#define MAIN_CTRL_SERVER_HPP_

#include "compute_device_ai.hpp"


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

    void SetIsQuite(bool isQuite) { isQuite = isQuite_; };

private:
    bool isQuite_;                  /**< 服务退出标志 */
    ComputeDeviceAI *computeDeviceAI;
};


#endif