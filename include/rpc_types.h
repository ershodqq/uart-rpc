#ifndef RPC_TYPES_H
#define RPC_TYPES_H
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

typedef enum {
  RPC_OK = 0,
  RPC_ERR_TIMEOUT = 1,
  RPC_ERR_NOFUNC = 2,
  RPC_ERR_BADFRAME = 3,
  RPC_ERR_CRC = 4,
  RPC_ERR_INTERNAL = 5
} rpc_status_t;

#endif
