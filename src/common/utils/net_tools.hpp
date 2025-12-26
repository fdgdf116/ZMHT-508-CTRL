#ifndef NET_TOOLS_HPP_
#define NET_TOOLS_HPP_

#include <stdint.h>

uint64_t ntohll(uint64_t netlonglong)
{
#if __BYTE_ORDER == __BIG_ENDIAN
    return netlonglong;
#else
    return __bswap_64(netlonglong);
#endif
}

uint64_t htonll(uint64_t hostlonglong)
{
#if __BYTE_ORDER == __BIG_ENDIAN
    return hostlonglong;
#else
    return __bswap_64(hostlonglong);
#endif
}


#endif