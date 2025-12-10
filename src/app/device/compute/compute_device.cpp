#include "compute_device.hpp"

#include "compute_device_ai.hpp"


/**
 * @brief 创建计算机类型设备
 * @param [in] type: 计算机设备类型
 * @return 返回计算机类型设备指针，失败返回nullptr
 */
ComputeDeviceSharedPtr CreateComputeDevice(std::string &type)
{
    ComputeDeviceSharedPtr computeDevice;

    do {
        if (type == AI_BOARD_TYPE_NAME) {
            computeDevice = std::make_shared<ComputeDeviceAI>();
        } else if (type == SAVE_BOARD_TYPE_NAME) {

        } else {
            ;
        }

        if (computeDevice) {
            break;
        } else {
            ;
        }

        computeDevice = nullptr;

    } while (0);

    return computeDevice;
}