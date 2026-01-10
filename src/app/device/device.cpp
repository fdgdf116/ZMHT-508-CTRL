/**
 * Description: 
 * Author: james poul
 * Date: 2025-12-30 22:23:14
 * LastEditTime: 2026-01-04 00:57:28
 * LastEditors: james poul
 */
#include "device.hpp"

#include "compute_device_ai.hpp"
#include "compute_device_save.hpp"
#include "compute_device_interface.hpp"
#include "comm_device_upper.hpp"
#include "sensor_device_geosun.hpp"
#include "compute_device_ctrl.hpp"


/**
 * @brief 创建设备
 * @param [in] type: 设备类型
 * @param [in] name: 设备名称
 * @return 返回计算机类型设备指针，失败返回nullptr
 */
DeviceSharedPtr CreateDevice(DeviceType_e type, std::string &name)
{
    DeviceSharedPtr device;

    do {
        switch (type) {
            case DEVICE_COMPUTE: 
            {
                if (name == AI_BOARD_TYPE_NAME) {
                    device = std::make_shared<ComputeDeviceAI>();
                } else if (name == SAVE_BOARD_TYPE_NAME) {
                    device = std::make_shared<ComputeDeviceSave>();
                } else if (name == INTERFACE_BOARD_TYPE_NAME_ONE){
                    device = std::make_shared<ComputeDeviceInterface>(1,false, DEVICE_ID_IF1_BOARD);
                } else if( name == INTERFACE_BOARD_TYPE_NAME_TWO){
                    device = std::make_shared<ComputeDeviceInterface>(3,false, DEVICE_ID_IF2_BOARD);
                } else if( name == INTERFACE_BOARD_TYPE_NAME_THREE){
                    device = std::make_shared<ComputeDeviceInterface>(5,false, DEVICE_ID_IF3_BOARD);
                } else if (name == MASTER_CTL_BOARD_TYPE_NAME) {
                    device = std::make_shared<ComputeDeviceCtrl>();
                } else {
                    ;
                }
                break;
            }

            case DEVICE_SENOR:
            {
                if (name == GEOSUN_POS_TYPE_NAME) {
                    device = std::make_shared<SensorDeviceGeosun>();
                } else {
                    ;
                }
                break;
            }

            case DEVICE_COMM:
            {
                if (name == UPPER_COMM_TYPE_NAME) {
                    device = std::make_shared<CommDeviceUpper>();
                } else {
                    ;
                }
                break;
            }
            default:
                break;
        }
        

        if (device) {
            break;
        } else {
            ;
        }

        device = nullptr;

    } while (0);

    return device;
}