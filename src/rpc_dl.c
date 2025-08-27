#include "rpc_dl.h"
#include "rpc_config.h"
#include "uart_hal.h"
#include "crc16.h"
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

static uint8_t txbuf[RPC_MAX_FRAME*2];
static uint8_t frame[RPC_MAX_FRAME];
static size_t rx_len;
static int state;

static void put_escaped(uint8_t b, size_t* idx){
    if(b==RPC_FLAG || b==RPC_ESC){ txbuf[(*idx)++]=RPC_ESC; txbuf[(*idx)++]=b^RPC_ESC_XOR; }
    else { txbuf[(*idx)++]=b; }
}

bool rpc_dl_send(uint8_t seq, uint8_t type, const uint8_t* payload, uint16_t len){
    if(len>RPC_MAX_PAYLOAD) return false;
    uint8_t header[4];
    header[0]=(uint8_t)(len&0xFF);
    header[1]=(uint8_t)((len>>8)&0xFF);
    header[2]=seq;
    header[3]=type;

    uint16_t crc=crc16_ccitt(header,4,RPC_CRC16_INIT);
    crc=crc16_ccitt(payload,len,crc);

    size_t i=0; txbuf[i++]=RPC_FLAG;
    for(int k=0;k<4;k++) put_escaped(header[k],&i);
    for(uint16_t k=0;k<len;k++) put_escaped(payload[k],&i);
    put_escaped((uint8_t)(crc&0xFF),&i);
    put_escaped((uint8_t)((crc>>8)&0xFF),&i);
    txbuf[i++]=RPC_FLAG;

    return uart_write(txbuf,i)==i;
}

static void frame_ready(const uint8_t* b, size_t n){
    if(n<6) return;
    uint16_t len = (uint16_t)b[0] | ((uint16_t)b[1]<<8);
    if(len>RPC_MAX_PAYLOAD) return;
    uint16_t crc_calc = crc16_ccitt(b,4,RPC_CRC16_INIT);
    crc_calc = crc16_ccitt(b+4,len,crc_calc);
    uint16_t crc_rx = (uint16_t)b[4+len] | ((uint16_t)b[5+len]<<8);
    if(crc_calc!=crc_rx) return;
    extern void rpc_transport_rx(const uint8_t*, uint16_t);
    rpc_transport_rx(b, (uint16_t)(len+6));
}

bool rpc_dl_poll(void){
    uint8_t c; size_t got = uart_read(&c, 1);
    if(!got) return false;
    if(c==RPC_FLAG){
        if(state==1){ frame_ready(frame,rx_len); }
        rx_len=0; state=1; return true;
    }
    if(state!=1) return true;
    if(c==RPC_ESC){
        uint8_t d; if(uart_read(&d,1)==0){ state=0; rx_len=0; return true; }
        frame[rx_len++]=d^RPC_ESC_XOR; return true;
    }
    frame[rx_len++]=c; return true;
}
