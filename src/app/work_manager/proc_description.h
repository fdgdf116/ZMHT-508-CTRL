#ifndef __PROC_DESCRIPTION_H_
#define __PROC_DESCRIPTION_H_
#include <stdint.h>
#include <stddef.h>

typedef enum {
    FIELD_UINT8 = 1,
    FIELD_UINT16 = 2,
    FIELD_UINT32 = 4,
    FIELD_UINT64 = 8,
    FIELD_INT8 = -1,
    FIELD_INT16 = -2,
    FIELD_INT32 = -4,
    FIELD_INT64 = -8,
    FIELD_BUFFER = 100,      // 指针类型
    FIELD_FIXED_ARRAY = 101, // 固定数组
    FIELD_END = 255          // 结束标记
} field_type_t;

// 字段描述符
typedef struct {
    const char *name;
    field_type_t type;
    size_t offset;
    long size;           // 
    size_t count;          // 数组元素个数
} field_descriptor_t;

// 协议描述符
typedef struct {
    const char *name;
    size_t struct_size;
    const field_descriptor_t *fields;
} protocol_descriptor_t;

// 协议解析函数指针
typedef int (*protocol_parser_t)(void *obj, const void *data, size_t data_len);

// 协议注册和解析接口
int protocol_register(const protocol_descriptor_t *desc);
int protocol_parse(const char *protocol_name, void *obj, const void *data, size_t data_len);
const protocol_descriptor_t *protocol_get(const char *name);
#endif