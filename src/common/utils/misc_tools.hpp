#ifndef MISC_TOOLS_HPP_
#define MISC_TOOLS_HPP_

#include <string.h>
#include <stdbool.h>



/**
 * @brief 检查字符串是否包含指定子字符串
 * 
 * @param str 源字符串
 * @param substr 要查找的子字符串
 * @return true 包含子字符串
 * @return false 不包含子字符串
 */
inline bool StrContains(const char *str, const char *substr) 
{
    if (str == NULL || substr == NULL) {
        return false;
    }
    return strstr(str, substr) != NULL;
}



#endif