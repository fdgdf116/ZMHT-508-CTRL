/**
 * @file    config_manager.cpp
 * @brief   配置管理模块
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */



#include "config_manager.hpp"

#include <fstream>
#include <mutex>

static std::mutex cameraConfigMutex;

/**
 * @brief 构造函数
 */
ConfigManager::ConfigManager()
{

}


/**
 * @brief 析构函数
 */
ConfigManager::~ConfigManager()
{
    
}

/**
 * @brief 读取网络配置信息
 * @param [out] config: 读取到的配置信息
 * @return 参考app_config.h错误码定义
 */
int ConfigManager::ReadNetConfig(NetConfigType_t &config)
{
    int ret = FW_SUCCESS;

    std::string filePath = FIRMEWARE_APP_HOME_PATH + std::string("/") + NET_CONFIG_FILE_PATH;
    std::ifstream file(filePath);
    json json;
    
    try {

        do {
            if (!file.is_open()) {
                FWLOG_ERROR("Cannot open net config file:%s", filePath.c_str());
                ret = FW_ERROR;
                break;
            }

            file >> json;

            config.upper.NIC                        = json["Upper"]["TcpServer"]["NIC"];
            config.upper.ListenCmdPort              = json["Upper"]["TcpServer"]["ListenPort"]["CmdPort"];
            config.upper.ListenAiDataPort           = json["Upper"]["TcpServer"]["ListenPort"]["AiDataPort"];
            config.upper.ListenInterfaceDataPort    = json["Upper"]["TcpServer"]["ListenPort"]["InterfaceDataPort"];

            config.ai_board.PeerAddr                = json["AiBoard"]["TcpClient"]["PeerAddr"];
            config.ai_board.PeerCmdPort             = json["AiBoard"]["TcpClient"]["PeerPort"]["CmdPort"];

            config.save_board.PeerAddr              = json["SaveBoard"]["TcpClient"]["PeerAddr"];
            config.save_board.PeerCmdPort           = json["SaveBoard"]["TcpClient"]["PeerPort"]["CmdPort"];

            config.geosun_pos.NIC                   = json["GeosunPos"]["TcpServer"]["NIC"];
            config.geosun_pos.ListenPosDataPort     = json["GeosunPos"]["TcpServer"]["ListenPort"]["PosDataPort"];

#if CONFIG_MANAGER_DEBUG_EN
            FWLOG_INFO("Read net %s config success!", filePath.c_str());
            FWLOG_INFO("Upper    : NIC(%s) ListenCmdPort (%s) ListenAiDataPort(%s) ListenInterfaceDataPort.", \
                        config.upper.NIC.c_str(), config.upper.ListenCmdPort.c_str(), \
                        config.upper.ListenAiDataPort.c_str(), config.upper.ListenInterfaceDataPort.c_str());
            FWLOG_INFO("GeosunPos: NIC(%s) ListenPosDataPort(%s).", config.geosun_pos.NIC.c_str(), config.geosun_pos.ListenPosDataPort.c_str());
            FWLOG_INFO("AiBoard  : PeerAddr(%s) PeerCmdPort(%s).", config.ai_board.PeerAddr.c_str(), config.ai_board.PeerCmdPort.c_str());
            FWLOG_INFO("SaveBoard: PeerAddr(%s) PeerCmdPort(%s).", config.save_board.PeerAddr.c_str(), config.save_board.PeerCmdPort.c_str());
#endif

        } while (0);

    } catch(const std::exception& e) {
        FWLOG_ERROR("Nlohmann::json: parse %s json file failed, throw exception %s", filePath.c_str(), e.what());
        ret = FW_ERROR;
    }

    if (file.is_open()) {
        file.close();
    }

    return ret;
}

/**
 * @brief 写入网络配置信息
 * @param [in] config: 待写入的配置信息
 * @return 参考app_config.h错误码定义
 */
int ConfigManager::WriteNetConfig(const NetConfigType_t &config)
{
    int ret = FW_SUCCESS;

    std::string filePath = FIRMEWARE_APP_HOME_PATH + std::string("/") + NET_CONFIG_FILE_PATH;
    std::ofstream outFile(filePath);
    json json;
    
    try {

        do {
  
            json["Upper"]["TcpServer"]["NIC"] = config.upper.NIC;
            json["Upper"]["TcpServer"]["ListenPort"]["CmdPort"] = config.upper.ListenCmdPort;
            json["Upper"]["TcpServer"]["ListenPort"]["AiDataPort"] = config.upper.ListenAiDataPort;
            json["Upper"]["TcpServer"]["ListenPort"]["InterfaceDataPort"] = config.upper.ListenInterfaceDataPort;

            json["AiBoard"]["TcpClient"]["PeerAddr"] = config.ai_board.PeerAddr;
            json["AiBoard"]["TcpClient"]["PeerPort"]["CmdPort"] = config.ai_board.PeerCmdPort;

            json["SaveBoard"]["TcpClient"]["PeerAddr"] = config.save_board.PeerAddr;
            json["SaveBoard"]["TcpClient"]["PeerPort"]["CmdPort"] = config.save_board.PeerCmdPort;

            json["GeosunPos"]["TcpServer"]["NIC"] = config.geosun_pos.NIC;
            json["GeosunPos"]["TcpServer"]["ListenPort"]["PosDataPort"] = config.geosun_pos.ListenPosDataPort;

            if (!outFile.is_open()) {
                FWLOG_ERROR("Cannot open net config file for writing: %s", filePath.c_str());
                ret = FW_ERROR;
                break;
            }

            outFile << json.dump(4);

        } while (0);

    } catch(const std::exception& e) {
        FWLOG_ERROR("Nlohmann::json: write %s json file failed, throw exception %s", filePath.c_str(), e.what());
        ret = FW_ERROR;
    }

    if (outFile.is_open()) {
        outFile.close();
    }

    return ret;
}


/**
 * @brief 读取KB文件配置信息
 * @param [out] config: 读取到的配置信息
 * @return 参考app_config.h错误码定义
 */
int ConfigManager::ReadKbCalibFileConfig(KbFileConfigType_t &config)
{
    int ret = FW_SUCCESS;

    std::string filePath = FIRMEWARE_APP_HOME_PATH + std::string("/") + KB_FILE_CONFIG_PATH;
    std::ifstream file(filePath);
    json json;
    
    try {

        do {
            if (!file.is_open()) {
                FWLOG_ERROR("Cannot open kb file config file:%s", filePath.c_str());
                ret = FW_ERROR;
                break;
            }

            file >> json;
            
            config.interface1.Camera1KbFilePath    = json["Interface1"]["Camera1KbFilePath"];
            config.interface1.Camera2KbFilePath    = json["Interface1"]["Camera2KbFilePath"];
            config.interface1.Camera3KbFilePath    = json["Interface1"]["Camera3KbFilePath"];

            config.interface2.Camera1KbFilePath    = json["Interface2"]["Camera1KbFilePath"];
            config.interface2.Camera2KbFilePath    = json["Interface2"]["Camera2KbFilePath"];
            config.interface2.Camera3KbFilePath    = json["Interface2"]["Camera3KbFilePath"];

            config.interface3.Camera1KbFilePath    = json["Interface3"]["Camera1KbFilePath"];
            config.interface3.Camera2KbFilePath    = json["Interface3"]["Camera2KbFilePath"];
            config.interface3.Camera3KbFilePath    = json["Interface3"]["Camera3KbFilePath"];

#if CONFIG_MANAGER_DEBUG_EN
            FWLOG_INFO("Interface1 Camera1KbFilePath:%s", config.interface1.Camera1KbFilePath.c_str());
            FWLOG_INFO("Interface1 Camera2KbFilePath:%s", config.interface1.Camera2KbFilePath.c_str());
            FWLOG_INFO("Interface1 Camera3KbFilePath:%s", config.interface1.Camera3KbFilePath.c_str());
            
            FWLOG_INFO("Interface2 Camera1KbFilePath:%s", config.interface2.Camera1KbFilePath.c_str());
            FWLOG_INFO("Interface2 Camera2KbFilePath:%s", config.interface2.Camera2KbFilePath.c_str());
            FWLOG_INFO("Interface2 Camera3KbFilePath:%s", config.interface2.Camera3KbFilePath.c_str());
            
            FWLOG_INFO("Interface3 Camera1KbFilePath:%s", config.interface3.Camera1KbFilePath.c_str());
            FWLOG_INFO("Interface3 Camera2KbFilePath:%s", config.interface3.Camera2KbFilePath.c_str());
            FWLOG_INFO("Interface3 Camera3KbFilePath:%s", config.interface3.Camera3KbFilePath.c_str());
#endif

        } while (0);

    } catch(const std::exception& e) {
        FWLOG_ERROR("Nlohmann::json: parse %s json file failed, throw exception %s", filePath.c_str(), e.what());
        ret = FW_ERROR;
    }

    if (file.is_open()) {
        file.close();
    }

    return ret;
}

/**
 * @brief 写入KB文件配置信息
 * @param [in] config: 待写入的配置信息
 * @return 参考app_config.h错误码定义
 */
int ConfigManager::WriteKbCalibFileConfig(const KbFileConfigType_t &config)
{
    int ret = FW_SUCCESS;

    std::string filePath = FIRMEWARE_APP_HOME_PATH + std::string("/") + KB_FILE_CONFIG_PATH;
    std::ofstream outFile(filePath);
    json json;
    
    try {

        do {

            json["Interface1"]["Camera1KbFilePath"] = config.interface1.Camera1KbFilePath;
            json["Interface1"]["Camera2KbFilePath"] = config.interface1.Camera2KbFilePath;
            json["Interface1"]["Camera3KbFilePath"] = config.interface1.Camera3KbFilePath;

            json["Interface2"]["Camera1KbFilePath"] = config.interface2.Camera1KbFilePath;
            json["Interface2"]["Camera2KbFilePath"] = config.interface2.Camera2KbFilePath;
            json["Interface2"]["Camera3KbFilePath"] = config.interface2.Camera3KbFilePath;

            json["Interface3"]["Camera1KbFilePath"] = config.interface3.Camera1KbFilePath;
            json["Interface3"]["Camera2KbFilePath"] = config.interface3.Camera2KbFilePath;
            json["Interface3"]["Camera3KbFilePath"] = config.interface3.Camera3KbFilePath;
  

            if (!outFile.is_open()) {
                FWLOG_ERROR("Cannot open kb file config file for writing: %s", filePath.c_str());
                ret = FW_ERROR;
                break;
            }

            outFile << json.dump(4);

        } while (0);

    } catch(const std::exception& e) {
        FWLOG_ERROR("Nlohmann::json: write %s json file failed, throw exception %s", filePath.c_str(), e.what());
        ret = FW_ERROR;
    }

    if (outFile.is_open()) {
        outFile.close();
    }

    return ret;
}



/**
 * @brief 读取相机配置信息
 * @param [out] config: 读取到的配置信息
 * @return 参考app_config.h错误码定义
 */
int ConfigManager::ReadCameraConfig(CameraConfigType_t &config)
{
    std::lock_guard<std::mutex> lock(cameraConfigMutex);
    return ReadCameraConfigUnlocked(config);
}

int ConfigManager::UpdateCameraConfig(const std::function<void(CameraConfigType_t &)> &update)
{
    std::lock_guard<std::mutex> lock(cameraConfigMutex);
    CameraConfigType_t config;
    if (ReadCameraConfigUnlocked(config) != FW_SUCCESS) {
        return FW_ERROR;
    }
    update(config);
    return WriteCameraConfigUnlocked(config);
}

int ConfigManager::ReadCameraConfigUnlocked(CameraConfigType_t &config)
{
    int ret = FW_SUCCESS;

    std::string filePath = FIRMEWARE_APP_HOME_PATH + std::string("/") + CAMERA_CONFIG_PATH;
    std::ifstream file(filePath);
    json json;
    
    try {

        do {
            if (!file.is_open()) {
                FWLOG_ERROR("Cannot open camera config file:%s", filePath.c_str());
                ret = FW_ERROR;
                break;
            }

            file >> json;

            for (size_t i = 0; i < ARRAY_SIZE(config.camera); i++) {
                std::string key = "Camera" + std::to_string(i + 1);
                config.camera[i].cameraVersion = json[key]["CameraVersion"];
                config.camera[i].cameraSerial  = json[key]["CameraSerial"];
                config.camera[i].triggerMode   = json[key]["CameraTriggerMode"];
                config.camera[i].expTime       = json[key]["CameraExpTime"];
                config.camera[i].workMode      = json[key]["CameraPhotoMode"];
            }

            config.extTriggerSelect      = json.value("ExtTriggerCycleSelect", CAMERA_EXT_TRIGGER_FIXED_PARAM);

#if CONFIG_MANAGER_DEBUG_EN

            for (size_t i = 0; i < ARRAY_SIZE(config.camera); i++) {
                FWLOG_INFO("Camera %zu: version(%s) serial(%s) triggerMode(%d) expTime(%d) photoMode(%d)", i, config.camera[i].cameraVersion.c_str(), \
                            config.camera[i].cameraSerial.c_str(), config.camera[i].triggerMode, config.camera[i].expTime, config.camera[i].workMode);
            }
            FWLOG_INFO("extTriggerCycleSelect(%d)", config.extTriggerSelect);
#endif

        } while (0);

    } catch(const std::exception& e) {
        FWLOG_ERROR("Nlohmann::json: parse %s json file failed, throw exception %s", filePath.c_str(), e.what());
        ret = FW_ERROR;
    }

    if (file.is_open()) {
        file.close();
    }

    return ret;
}

/**
 * @brief 写入相机配置信息
 * @param [in] config: 待写入的配置信息
 * @return 参考app_config.h错误码定义
 */
int ConfigManager::WriteCameraConfigUnlocked(const CameraConfigType_t &config)
{
    int ret = FW_SUCCESS;

    std::string filePath = FIRMEWARE_APP_HOME_PATH + std::string("/") + CAMERA_CONFIG_PATH;
    std::ofstream outFile(filePath);
    json json;
    
    try {

        do {

            for (size_t i = 0; i < ARRAY_SIZE(config.camera); i++) {
                std::string key = "Camera" + std::to_string(i + 1);
                json[key]["CameraVersion"]      = config.camera[i].cameraVersion;
                json[key]["CameraSerial"]       = config.camera[i].cameraSerial;
                json[key]["CameraTriggerMode"]  = config.camera[i].triggerMode;
                json[key]["CameraExpTime"]      = config.camera[i].expTime;
                json[key]["CameraPhotoMode"]    = config.camera[i].workMode;
            }

            json["ExtTriggerCycleSelect"] = config.extTriggerSelect;

            if (!outFile.is_open()) {
                FWLOG_ERROR("Cannot open camera config file for writing: %s", filePath.c_str());
                ret = FW_ERROR;
                break;
            }

            outFile << json.dump(4);

        } while (0);

    } catch(const std::exception& e) {
        FWLOG_ERROR("Nlohmann::json: write %s json file failed, throw exception %s", filePath.c_str(), e.what());
        ret = FW_ERROR;
    }

    if (outFile.is_open()) {
        outFile.close();
    }

    return ret;
}
