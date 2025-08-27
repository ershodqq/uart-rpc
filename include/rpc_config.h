#ifndef RPC_CONFIG_H
#define RPC_CONFIG_H

#define RPC_MAX_PAYLOAD          256
#define RPC_MAX_FRAME            (RPC_MAX_PAYLOAD + 12)
#define RPC_MAX_FUNCS            16
#define RPC_MAX_PENDING_CALLS    8
#define RPC_DEFAULT_TIMEOUT_MS   500

#define RPC_FLAG                 0x7E
#define RPC_ESC                  0x7D
#define RPC_ESC_XOR              0x20

#define RPC_CRC16_INIT           0xFFFF
#define RPC_CRC16_POLY           0x1021

#endif
