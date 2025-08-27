#ifndef RPC_DL_H
#define RPC_DL_H
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

bool rpc_dl_send(uint8_t seq, uint8_t type, const uint8_t* payload, uint16_t len);
bool rpc_dl_poll(void);

#define RPC_DL_TYPE_DATA   0x01

#endif
