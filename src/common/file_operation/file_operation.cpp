#include "file_operation.hpp"

#include <sys/stat.h>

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
