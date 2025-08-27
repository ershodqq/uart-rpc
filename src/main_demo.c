#include "rpc_app.h"
#include "rpc_transport.h"
#include "uart_hal.h"
#include "os.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>

static void client_task(void* arg){
  (void)arg; os_sleep_ms(50);
  uint8_t req[8]={1,0,0,0, 2,0,0,0};
  uint8_t resp[32]; uint16_t rlen=sizeof(resp);
  rpc_status_t st = rpc_call(RPC_FUNC_ADD32, req, 8, resp, &rlen, 200);
  if(st==RPC_OK && rlen==4){
    uint32_t s=(uint32_t)resp[0]|((uint32_t)resp[1]<<8)|((uint32_t)resp[2]<<16)|((uint32_t)resp[3]<<24);
    printf("ADD32 = %u\n", s);
  } else {
    printf("CALL ERR %d\n", (int)st);
  }
  for(;;) os_sleep_ms(1000);
}

int main(void){
  uart_init();
  rpc_start_tasks();
  os_thread_create("cli", client_task, NULL);
  for(;;) os_sleep_ms(1000);
}
