#include "rpc_app.h"
#include "rpc_transport.h"
#include "rpc_config.h"
#include "os.h"
#include "rpc_dl.h"
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

typedef struct { uint16_t id; rpc_fn_t fn; } entry_t;
static entry_t tbl[RPC_MAX_FUNCS];
static int nfuncs;

bool rpc_register(uint16_t func_id, rpc_fn_t fn){
  if(nfuncs>=RPC_MAX_FUNCS) return false; tbl[nfuncs].id=func_id; tbl[nfuncs].fn=fn; nfuncs++; return true;
}

int rpc_app_dispatch(uint16_t func_id, const uint8_t* in, uint16_t in_len, uint8_t* out, uint16_t* out_len){
  for(int i=0;i<nfuncs;i++) if(tbl[i].id==func_id) return tbl[i].fn(in,in_len,out,out_len);
  return -1;
}

static int fn_echo(const uint8_t* in, uint16_t in_len, uint8_t* out, uint16_t* out_len){
  uint16_t c = (*out_len < in_len)? *out_len : in_len; memcpy(out,in,c); *out_len=c; return 0;
}
static int fn_add32(const uint8_t* in, uint16_t in_len, uint8_t* out, uint16_t* out_len){
  if(in_len<8 || *out_len<4) return -1; uint32_t a = (uint32_t)in[0]|((uint32_t)in[1]<<8)|((uint32_t)in[2]<<16)|((uint32_t)in[3]<<24);
  uint32_t b = (uint32_t)in[4]|((uint32_t)in[5]<<8)|((uint32_t)in[6]<<16)|((uint32_t)in[7]<<24); uint32_t s=a+b; out[0]=s&0xFF; out[1]=(s>>8)&0xFF; out[2]=(s>>16)&0xFF; out[3]=(s>>24)&0xFF; *out_len=4; return 0;
}
static int fn_ver(const uint8_t* in, uint16_t in_len, uint8_t* out, uint16_t* out_len){
  const char* v="uart-rpc/1.0"; size_t n=strlen(v); if(*out_len<n) return -1; memcpy(out,v,n); *out_len=(uint16_t)n; return 0;
}

static void rx_task(void* arg){ (void)arg; for(;;){ rpc_dl_poll(); }}

void rpc_start_tasks(void){
  rpc_transport_init();
  rpc_register(RPC_FUNC_ECHO, fn_echo);
  rpc_register(RPC_FUNC_ADD32, fn_add32);
  rpc_register(RPC_FUNC_VER, fn_ver);
  os_thread_create("rx", rx_task, NULL);
}
