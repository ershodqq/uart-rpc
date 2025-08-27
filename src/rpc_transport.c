#include "rpc_transport.h"
#include "rpc_dl.h"
#include "rpc_config.h"
#include "os.h"
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

typedef struct {
  uint16_t id;
  os_sem_t sem;
  uint8_t* out;
  uint16_t* out_len;
  int status;
  bool used;
} pending_t;

static pending_t pend[RPC_MAX_PENDING_CALLS];
static uint8_t seq_ctr;
static os_mutex_t pend_mtx;

static bool send_msg(uint8_t kind, uint16_t call_id, uint16_t func_id, const uint8_t* p, uint16_t n){
  uint8_t buf[RPC_MAX_PAYLOAD];
  if(n+sizeof(rpc_hdr_t)>sizeof(buf)) return false;
  rpc_hdr_t h={call_id,func_id,kind,0};
  memcpy(buf,&h,sizeof(h));
  if(n) memcpy(buf+sizeof(h),p,n);
  return rpc_dl_send(seq_ctr++, 0x01, buf, (uint16_t)(sizeof(h)+n));
}

void rpc_transport_init(void){
  pend_mtx=os_mutex_create();
  for(int i=0;i<RPC_MAX_PENDING_CALLS;i++){ pend[i].id=0; pend[i].sem=os_sem_create(0); pend[i].used=false; pend[i].out=NULL; pend[i].out_len=NULL; pend[i].status=RPC_ERR_INTERNAL; }
}

static int find_slot(uint16_t id){
  for(int i=0;i<RPC_MAX_PENDING_CALLS;i++) if(pend[i].used && pend[i].id==id) return i; return -1;
}
static int alloc_slot(void){
  for(int i=0;i<RPC_MAX_PENDING_CALLS;i++) if(!pend[i].used) return i; return -1;
}

extern int rpc_app_dispatch(uint16_t func_id, const uint8_t* in, uint16_t in_len, uint8_t* out, uint16_t* out_len);

void rpc_transport_rx(const uint8_t* frame, uint16_t len){
  if(len<sizeof(rpc_hdr_t)+6) return;
  const uint8_t* p=frame+4;
  uint16_t pay_len = (uint16_t)frame[0] | ((uint16_t)frame[1]<<8);
  if(pay_len<sizeof(rpc_hdr_t)) return;
  const rpc_hdr_t* h=(const rpc_hdr_t*)p;
  const uint8_t* payload=p+sizeof(rpc_hdr_t);
  uint16_t pl=(uint16_t)(pay_len - sizeof(rpc_hdr_t));

  if(h->kind==RPC_KIND_RESP || h->kind==RPC_KIND_ERR){
    os_mutex_lock(pend_mtx);
    int idx=find_slot(h->call_id);
    if(idx>=0){
      if(h->kind==RPC_KIND_RESP && pend[idx].out && pend[idx].out_len){
        uint16_t copy = *pend[idx].out_len < pl ? *pend[idx].out_len : pl;
        memcpy(pend[idx].out, payload, copy);
        *pend[idx].out_len = copy;
        pend[idx].status = RPC_OK;
      } else {
        pend[idx].status = (h->kind==RPC_KIND_ERR)?RPC_ERR_INTERNAL:RPC_OK;
      }
      os_sem_give(pend[idx].sem);
    }
    os_mutex_unlock(pend_mtx);
    return;
  }

  if(h->kind==RPC_KIND_REQ){
    uint8_t out[RPC_MAX_PAYLOAD]; uint16_t out_len=sizeof(out);
    int r=rpc_app_dispatch(h->func_id,payload,pl,out,&out_len);
    if(r==0) send_msg(RPC_KIND_RESP,h->call_id,h->func_id,out,out_len);
    else send_msg(RPC_KIND_ERR,h->call_id,h->func_id,NULL,0);
    return;
  }
}

rpc_status_t rpc_call(uint16_t func_id, const uint8_t* req, uint16_t req_len,
                      uint8_t* resp, uint16_t* resp_len, uint32_t timeout_ms){
  static uint16_t call_id_ctr=1;
  uint16_t cid= (uint16_t)(call_id_ctr+1); call_id_ctr=cid;
  os_mutex_lock(pend_mtx);
  int idx=alloc_slot();
  if(idx<0){ os_mutex_unlock(pend_mtx); return RPC_ERR_INTERNAL; }
  pend[idx].used=true; pend[idx].id=cid; pend[idx].out=resp; pend[idx].out_len=resp_len; pend[idx].status=RPC_ERR_TIMEOUT;
  os_mutex_unlock(pend_mtx);

  if(!send_msg(RPC_KIND_REQ,cid,func_id,req,req_len)){
    os_mutex_lock(pend_mtx); pend[idx].used=false; os_mutex_unlock(pend_mtx);
    return RPC_ERR_INTERNAL;
  }

  bool ok=os_sem_take(pend[idx].sem, timeout_ms?timeout_ms:RPC_DEFAULT_TIMEOUT_MS);
  os_mutex_lock(pend_mtx);
  int st=pend[idx].status; pend[idx].used=false; os_mutex_unlock(pend_mtx);
  return ok? (st==0?RPC_OK:st) : RPC_ERR_TIMEOUT;
}
