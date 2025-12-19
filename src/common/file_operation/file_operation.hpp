#ifndef FILE_OPERATION_HPP_
#define FILE_OPERATION_HPP_


/**
 * @brief 判断文件是否存在
 * @param [in] filename: 文件路径
 * @return bool
 * @retval true: 存在
 * @retval false: 不存在
 */
bool fileExists(const char *filename);


/**
 * @brief 创建目录
 * @param [in] foldername: 目录字符串
 * @return bool
 * @retval true: 成功
 * @retval false: 失败
 */
bool CreateFolder(const char *foldername);



#endif