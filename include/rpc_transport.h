#ifndef RPC_TRANSPORT_H
#define RPC_TRANSPORT_H
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "rpc_types.h"

typedef enum { RPC_KIND_REQ = 0, RPC_KIND_RESP = 1, RPC_KIND_ERR = 2 } rpc_kind_t;

typedef struct __attribute__((packed)) {
  uint16_t call_id;
  uint16_t func_id;
  uint8_t  kind;
  uint8_t  reserved;
} rpc_hdr_t;

void rpc_transport_init(void);
void rpc_transport_rx(const uint8_t* frame, uint16_t len);
rpc_status_t rpc_call(uint16_t func_id, const uint8_t* req, uint16_t req_len,
                      uint8_t* resp, uint16_t* resp_len, uint32_t timeout_ms);

#endif
