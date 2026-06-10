#ifndef DISPATCHER_H
#define DISPATCHER_H

#include <stdint.h>


/* 命令上下文 */
typedef struct {
    uint8_t  channel;// 通道号
    uint16_t seq_num;// 序列号
    uint8_t  auth_level;// 认证级别
    uint8_t  protocol_ver;// 协议版本
} cmd_context_t;

/* 统一的命令处理函数签名 */
typedef int (*cmd_handler_fn)(const cmd_context_t *ctx,
                              const uint8_t *payload,
                              uint16_t len);

typedef struct {
    uint16_t       cmd_id;// 命令ID
    cmd_handler_fn cmd_fn;// 命令处理函数
    const char    *name;//  命令名称
} cmd_entry_t;

typedef struct {
    const cmd_entry_t *table;// 命令表
    uint16_t           count;// 命令数量
} dispatcher_handle_t;

/* 分发命令 */
int dispatcher_handle(dispatcher_handle_t *handle,
                      const cmd_context_t *ctx,
                      uint16_t cmd_id,
                      const uint8_t *payload,
                      uint16_t len);

#endif /* DISPATCHER_H */