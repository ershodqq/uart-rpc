#include "uart_hal.h"
#include <pthread.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include <stdint.h>
#include <stdbool.h>

#define RB_SIZE 4096
static uint8_t rb[RB_SIZE];
static size_t r_head, r_tail;
static pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cv = PTHREAD_COND_INITIALIZER;

static void rb_push(uint8_t b){ rb[r_head]=(b); r_head=(r_head+1)%RB_SIZE; }
static bool rb_pop(uint8_t* b){ if(r_tail==r_head) return false; *b=rb[r_tail]; r_tail=(r_tail+1)%RB_SIZE; return true; }

bool uart_init(void){ r_head=r_tail=0; return true; }

size_t uart_write(const uint8_t* data, size_t len){
    pthread_mutex_lock(&mtx);
    for(size_t i=0;i<len;i++){ rb_push(data[i]); }
    pthread_cond_broadcast(&cv);
    pthread_mutex_unlock(&mtx);
    return len;
}

size_t uart_read(uint8_t* byte, uint32_t timeout_ms){
    struct timespec ts; clock_gettime(CLOCK_REALTIME,&ts);
    unsigned long long ns=(unsigned long long)ts.tv_nsec + (unsigned long long)timeout_ms*1000000ULL;
    ts.tv_sec += ns/1000000000ULL; ts.tv_nsec = ns%1000000000ULL;
    pthread_mutex_lock(&mtx);
    while(!rb_pop(byte)){
        if(timeout_ms==0){ pthread_mutex_unlock(&mtx); return 0; }
        if(pthread_cond_timedwait(&cv,&mtx,&ts)==ETIMEDOUT){ pthread_mutex_unlock(&mtx); return 0; }
    }
    pthread_mutex_unlock(&mtx);
    return 1;
}
