#ifndef RPC_APP_H
#define RPC_APP_H
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "rpc_types.h"

typedef int (*rpc_fn_t)(const uint8_t* in, uint16_t in_len, uint8_t* out, uint16_t* out_len);

bool rpc_register(uint16_t func_id, rpc_fn_t fn);
void rpc_start_tasks(void);

#define RPC_FUNC_ECHO   0x0001
#define RPC_FUNC_ADD32  0x0002
#define RPC_FUNC_VER    0x0003

#endif
