#ifndef  __UTIL_H_
#define  __UTIL_H_

#include <iostream>
#include <string>

/**
 * @note TODO: 路径暂时使用bin/相对路径，由于程序会从脚本启动，后续修改为绝对路径
 */
#define TCP_CONFIG_PATH          "../config/NetConfig/tcp_config_tar.ini"




static unsigned char sum_crc(unsigned char *data, int len){
    unsigned char crc = 0;
    for(int i=0;i<len;i++){
        crc += data[i];
    }
    return crc;
}

static void byteswap16_inplace(uint8_t* buf, size_t len)
{
    size_t pairs = len / 2;  // 只处理成对的字节，多余 1 个就留着不动
    for (size_t i = 0; i < pairs; ++i) {
        size_t idx = i * 2;
        uint8_t tmp     = buf[idx];
        buf[idx]        = buf[idx + 1];
        buf[idx + 1]    = tmp;
    }
}
#endif






