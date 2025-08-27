# UART-RPC (RTOS) — Reference Implementation

Portable C implementation of a simple RPC protocol over UART, split into:

- **Application**: registry of remotely callable functions; RX task.
- **Transport**: request/response/error header, correlation by `call_id`, timeout handling.
- **Data-Link**: SLIP-like framing with `0x7E` flag, `0x7D` escape, CRC16-CCITT.
- **Physical**: UART HAL. For host build it is a loopback; on MCU implement `uart_hal.c` using your UART driver.

## Packet Formats

### Data-Link frame (on wire, after escaping)
```
FLAG 0x7E
LEN[0:1] (LE) — payload length in bytes = sizeof(transport_hdr)+payload
SEQ (1)
TYPE (1) — 0x01 DATA
PAYLOAD (LEN bytes) — transport header + body
CRC16 (LE) — over (LEN,SEQ,TYPE,PAYLOAD)
FLAG 0x7E
```

### Transport payload
```
struct rpc_hdr {
  uint16_t call_id;   // correlates request/response
  uint16_t func_id;   // remote function ID
  uint8_t  kind;      // 0=req, 1=resp, 2=err
  uint8_t  reserved;  // 0
};
<optional body bytes>
```

## Build (macOS/Linux, simulation)
```bash
git clone <your-repo-url> uart-rpc
cd uart-rpc
cmake -S . -B build -DBUILD_POSIX=ON
cmake --build build -j
./build/rpc_demo
```
You should see output like `ADD32 = 3`.

## Porting to MCU with FreeRTOS
1. Replace `src/uart_hal_posix.c` with your `uart_hal.c` using MCU UART (blocking TX, byte RX with timeout).
2. Define `USE_FREERTOS` in your MCU project and compile `src/os_freertos.c` instead of `os_posix.c`.
3. Provide a valid `FreeRTOSConfig.h` for your platform (example in `config/`).
4. Create the RX task by calling `rpc_start_tasks()` in your `main()` after UART/clock init.

## Adding Remote Functions
```c
static int fn_mul(const uint8_t* in, uint16_t in_len, uint8_t* out, uint16_t* out_len) { /* ... */ }
void init(void){ rpc_register(0x0042, fn_mul); }
```
Client side:
```c
uint8_t req[8]; /* args */
uint8_t resp[16]; uint16_t rlen=sizeof(resp);
rpc_status_t st = rpc_call(0x0042, req, sizeof(req), resp, &rlen, 500);
```

## Known Limitations
- One simple, best-effort retransmit strategy (none by default). No sliding window.
- No fragmentation beyond `RPC_MAX_PAYLOAD`.
- No security (auth/encryption).
- Head-of-line blocking if a callee is slow.

## Improvement Suggestions
- **Fragmentation/Reassembly**: add `FRAG_ID` and `OFFSET` fields.
- **Reliability**: add NACK/ACK, exponential backoff, and retransmissions.
- **Flow Control**: credit-based or XON/XOFF between peers.
- **Versioning**: protocol version in transport header; negotiate at startup.
- **Security**: HMAC tag over payload; optional AES-CTR.
- **Error Model**: richer error codes; include `errno`-like details in ERR.
- **Discovery**: `LIST_FUNCS` RPC and argument schema TLV.
- **Encoding**: switch payload to TLV/CBOR for extensibility and endian-safety.
- **Keepalive**: heartbeat messages to detect link loss.

## Drawbacks of RPC over UART
- Tight coupling between peers (IDs/protocol must match).
- Latency and head-of-line blocking under request/response semantics.
- Timeout tuning is environment-specific (noise, UART speed).
- Binary protocol debugging requires tooling (UART sniffer + decoder).

## How to Publish to GitHub
```bash
# create repo on github.com first (empty, no README), then:
git init
git add .
git commit -m "UART-RPC initial"
git branch -M main
git remote add origin https://github.com/<username>/<repo>.git
# create a Personal Access Token (classic) with repo scope and use it as password
# when prompted during the first push:
git push -u origin main
```

Share the link: `https://github.com/<username>/<repo>`.

## How to Link a "Deployed" Build (for reviewers)
For C firmware libraries there is no web deployment. Provide:
- The GitHub repo link.
- A CI badge (GitHub Actions) and a successful CI build log.
- Optionally attach `./build/rpc_demo` binary from the POSIX build as a release artifact.
