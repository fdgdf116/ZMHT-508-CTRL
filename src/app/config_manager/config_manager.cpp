/**
 * @file    config_manager.cpp
 * @brief   配置管理模块
 * @author  JiePenfei
 * @copyright ZMVision Technology
 */



#include "config_manager.hpp"

#include <fstream>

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

    std::string filePath = NET_CONFIG_FILE_PATH;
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

            config.upper.NIC            = json["Upper"]["TcpServer"]["NIC"];
            config.upper.ListenPort     = json["Upper"]["TcpServer"]["ListenPort"];
            config.ai_board.PeerAddr    = json["AiBoard"]["TcpClient"]["PeerAddr"];
            config.ai_board.PeerPort    = json["AiBoard"]["TcpClient"]["PeerPort"];
            config.save_board.PeerAddr  = json["SaveBoard"]["TcpClient"]["PeerAddr"];
            config.save_board.PeerPort  = json["SaveBoard"]["TcpClient"]["PeerPort"];
            config.geosun_pos.NIC       = json["GeosunPos"]["TcpServer"]["NIC"];
            config.geosun_pos.ListenPort = json["GeosunPos"]["TcpServer"]["ListenPort"];

#if CONFIG_MANAGER_DEBUG_EN
            FWLOG_INFO("Read net %s config success!", filePath.c_str());
            FWLOG_INFO("Upper    : NIC(%s) ListenPort(%s).", config.upper.NIC.c_str(), config.upper.ListenPort.c_str());
            FWLOG_INFO("GeosunPos: NIC(%s) ListenPort(%s).", config.geosun_pos.NIC.c_str(), config.geosun_pos.ListenPort.c_str());
            FWLOG_INFO("AiBoard  : PeerAddr(%s) PeerPort(%s).", config.ai_board.PeerAddr.c_str(), config.ai_board.PeerPort.c_str());
            FWLOG_INFO("SaveBoard: PeerAddr(%s) PeerPort(%s).", config.save_board.PeerAddr.c_str(), config.save_board.PeerPort.c_str());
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

    std::string filePath = NET_CONFIG_FILE_PATH;
    std::ofstream outFile(filePath);
    json json;
    
    try {

        do {
  
            json["Upper"]["TcpServer"]["NIC"] = config.upper.NIC;
            json["Upper"]["TcpServer"]["ListenPort"] = config.upper.ListenPort;
            json["AiBoard"]["TcpClient"]["PeerAddr"] = config.ai_board.PeerAddr;
            json["AiBoard"]["TcpClient"]["PeerPort"] = config.ai_board.PeerPort;
            json["SaveBoard"]["TcpClient"]["PeerAddr"] = config.save_board.PeerAddr;
            json["SaveBoard"]["TcpClient"]["PeerPort"] = config.save_board.PeerPort;
            json["GeosunPos"]["TcpServer"]["NIC"] = config.geosun_pos.NIC;
            json["GeosunPos"]["TcpServer"]["ListenPort"] = config.geosun_pos.ListenPort;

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

