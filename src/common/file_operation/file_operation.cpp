#include "file_operation.hpp"

#include <sys/stat.h>
#include <sys/types.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>


/**
 * @brief 判断文件是否存在
 * @param [in] filename: 文件路径
 * @return bool
 * @retval true: 存在
 * @retval false: 不存在
 */
bool fileExists(const char *filename) 
{
    struct stat buffer;
    return stat(filename, &buffer) == 0;
}

/**
 * @brief 创建目录
 * @param [in] foldername: 目录字符串
 * @return bool
 * @retval true: 成功
 * @retval false: 失败
 */
bool CreateFolder(const char *foldername)
{
    if (!foldername || strlen(foldername) == 0) {
        return false;
    }
    
    char tmp[1024];
    char *p = NULL;
    size_t len;
    
    snprintf(tmp, sizeof(tmp), "%s", foldername);
    len = strlen(tmp);
    
    if (tmp[len - 1] == '/') {
        tmp[len - 1] = '\0';
    }
    
    if (access(tmp, F_OK) == 0) {
        struct stat st;
        if (stat(tmp, &st) == 0 && S_ISDIR(st.st_mode)) {
            return true;
        }
    }

    // 递归创建目录
    for (p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            
            if (access(tmp, F_OK) != 0) {
                if (mkdir(tmp, 0755) != 0 && errno != EEXIST) {
                    return false;
                }
            }

            *p = '/';
        }
    }
    
    if (mkdir(tmp, 0755) != 0) {
        if (errno != EEXIST) {
            return false;
        }
    }
    
    return true;
}

