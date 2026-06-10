#include "dispatcher.h"
#include "Inos_Api.h"


int dispatcher_handle(dispatcher_handle_t *handle,
                      const cmd_context_t *ctx,
                      uint16_t cmd_id,
                      const uint8_t *payload,
                      uint16_t len)
{
 if(handle == NULL || ctx == NULL || payload == NULL) {
        Inos_Print("Invalid arguments");
        return -1;
    }

    for (uint16_t i = 0; i < handle->count; i++) {
        if (handle->table[i].cmd_id == cmd_id) {
            Inos_Print("Dispatching command: %s (ID: %u)", handle->table[i].name, cmd_id);
            return handle->table[i].cmd_fn(ctx, payload, len);
        }
    }

    Inos_Print("Unknown command ID: %u", cmd_id);
    return -1; // 未找到命令
}
