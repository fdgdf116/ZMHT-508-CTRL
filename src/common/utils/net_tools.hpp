#ifndef NET_TOOLS_HPP_
#define NET_TOOLS_HPP_

#include <stdint.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <net/if.h>
#include <arpa/inet.h>
#include <unistd.h>

#include "app_config.h"


inline uint64_t ntohll(uint64_t netlonglong)
{
#if __BYTE_ORDER == __BIG_ENDIAN
    return netlonglong;
#else
    return __bswap_64(netlonglong);
#endif
}

inline uint64_t htonll(uint64_t hostlonglong)
{
#if __BYTE_ORDER == __BIG_ENDIAN
    return hostlonglong;
#else
    return __bswap_64(hostlonglong);
#endif
}


/**
 * 获取指定网卡的IPv4地址
 * @param [in] ifname: 网卡名称
 * @param [out] ip: ip地址
* @return 参考app_config.h错误码定义
 */
inline int GetIpAddrForInterface(const char* ifname, std::string &ip) 
{
    int fd;
    struct ifreq ifr;
    
    if (!ifname) {
        FWLOG_ERROR("Invalid param!");
        return FW_ERROR;
    }
    
    // 创建socket
    fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
        FWLOG_ERROR("Create socket failed!");
        return FW_ERROR;
    }
    
    // 设置接口名称
    strncpy(ifr.ifr_name, ifname, IFNAMSIZ - 1);
    
    // 获取IP地址
    if (ioctl(fd, SIOCGIFADDR, &ifr) < 0) {
        FWLOG_ERROR("ioctl SIOCGIFADDR failed!");
        close(fd);
        return FW_ERROR;
    }
    
    // 转换为字符串
    struct sockaddr_in* addr = (struct sockaddr_in*)&ifr.ifr_addr;
    const char* ip_str = inet_ntoa(addr->sin_addr);
    if (ip_str) {
        ip = ip_str;
    } else {
        close(fd);
        return FW_ERROR;
    }
    
    close(fd);
    return FW_SUCCESS;
}




#endif