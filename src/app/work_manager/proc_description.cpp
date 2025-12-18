// protocol_descriptor.c
#include "proc_description.h"
#include <string.h>
#include "common.h"
#include "fw_log.hpp"
#define MAX_PROTOCOLS 32

static const protocol_descriptor_t *g_protocols[MAX_PROTOCOLS];
static int g_protocol_count = 0;

int protocol_register(const protocol_descriptor_t *desc)
{
    if (g_protocol_count >= MAX_PROTOCOLS || !desc) {
        return -1;
    }
    
    g_protocols[g_protocol_count++] = desc;
    return 0;
}

const protocol_descriptor_t *protocol_get(const char *name)
{
    if(!name)
        return NULL;
    FWLOG_INFO("name : %s",name);
    for (int i = 0; i < g_protocol_count; i++) {
        FWLOG_INFO("name : %s",g_protocols[i]->name);
        if (strcmp(g_protocols[i]->name, name) == 0) {
            FWLOG_INFO("success!");
            return g_protocols[i];
        }
    }
    return NULL;
}

static uint16_t ntohs_impl(uint16_t value)
{
    return (value >> 8) | (value << 8);
}

static uint32_t ntohl_impl(uint32_t value)
{
    return ((value >> 24) & 0x000000FF) |
           ((value >> 8)  & 0x0000FF00) |
           ((value << 8)  & 0x00FF0000) |
           ((value << 24) & 0xFF000000);
}

//协议名称-传出参数(填充好的有效数据结构)-有效数据-有效数据整体长度
int protocol_parse(const char *protocol_name, void *obj, const void *data, size_t data_len)
{
    if (!protocol_name) {
        // *(char **)obj = (char *)data;
        return -1;
    }
    FWLOG_INFO("11111");
    const protocol_descriptor_t *desc = protocol_get(protocol_name);
    FWLOG_INFO("22222");
    if (!desc || !obj || !data) {
        return -1;
    }
    FWLOG_INFO("22222");
    
    const field_descriptor_t *field = desc->fields;
    size_t offset = 0;
    
    while (field->type != FIELD_END) {
        if (offset >= data_len) {
            break;
        }
        
        void *field_ptr = (char *)obj + field->offset;
        const void *data_ptr = (const char *)data + offset;
        
        switch (field->type) {
            case FIELD_UINT8:
                *(uint8_t *)field_ptr = *(const uint8_t *)data_ptr;
                // printf("### 8 field_ptr: 0x%x \r\n", *(uint8_t *)field_ptr);
                offset += 1;
                break;
                
            case FIELD_UINT16: {
                uint16_t value = *(const uint16_t *)data_ptr;
                *(uint16_t *)field_ptr = ntohs(value);
                // printf("### 16 field_ptr: 0x%x \r\n", *(uint16_t *)field_ptr);
                offset += 2;
                break;
            }
                
            case FIELD_UINT32: {
                uint32_t value = *(const uint32_t *)data_ptr;
                *(uint32_t *)field_ptr = ntohl(value);
                // printf("### 32 field_ptr: 0x%x \r\n", *(uint32_t *)field_ptr);

                offset += 4;
                break;
            }
                
            case FIELD_UINT64: {
                const uint32_t *ptr = (const uint32_t *)data_ptr;
                uint32_t high = ntohl(ptr[0]);
                uint32_t low = ntohl(ptr[1]);
                *(uint64_t *)field_ptr = ((uint64_t)high << 32) | low;
                // printf("### 64 field_ptr: 0x%lx \r\n", *(uint64_t *)field_ptr);

                offset += 8;
                break;
            }
                
            case FIELD_BUFFER:{
                // 指针类型，指向数据区
                *(char **)field_ptr = (char *)data + offset;
                size_t copy_size = (field->size > 0)?((data_len - offset < field->size) ? (data_len - offset) : field->size)
                            :((field->size < 0)?(data_len - offset + field->size) : (data_len - offset));
                offset += copy_size;
                break;
            }
            case FIELD_FIXED_ARRAY: {
                size_t copy_size = (data_len - offset < field->size) ? 
                                  (data_len - offset) : field->size;
                memcpy(field_ptr, data_ptr, copy_size);
                offset += copy_size;
                break;
            }
            default:{
                // 其他类型可以类似扩展
                break;
            }
        }
        
        field++;
    }
    
    return 0;
}