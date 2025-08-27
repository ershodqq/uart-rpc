#include <errno.h>
#include "os.h"
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdint.h>
#include <stdbool.h>

typedef struct { pthread_mutex_t m; } mtx_t;
typedef struct { pthread_mutex_t m; pthread_cond_t c; unsigned count; } sem_t;

typedef struct { size_t isz, cap, r, w, n; uint8_t* buf; pthread_mutex_t m; pthread_cond_t csend; pthread_cond_t crecv; } queue_t;

os_mutex_t os_mutex_create(void){ mtx_t* x=(mtx_t*)malloc(sizeof(mtx_t)); pthread_mutex_init(&x->m,NULL); return x; }
void os_mutex_lock(os_mutex_t m){ pthread_mutex_lock(&((mtx_t*)m)->m); }
void os_mutex_unlock(os_mutex_t m){ pthread_mutex_unlock(&((mtx_t*)m)->m); }

os_sem_t os_sem_create(unsigned initial){ sem_t* s=(sem_t*)malloc(sizeof(sem_t)); pthread_mutex_init(&s->m,NULL); pthread_cond_init(&s->c,NULL); s->count=initial; return s; }
void os_sem_give(os_sem_t s){ sem_t* x=(sem_t*)s; pthread_mutex_lock(&x->m); x->count++; pthread_cond_signal(&x->c); pthread_mutex_unlock(&x->m); }
bool os_sem_take(os_sem_t s, uint32_t timeout_ms){ sem_t* x=(sem_t*)s; struct timespec ts; clock_gettime(CLOCK_REALTIME,&ts); unsigned long long ns=(unsigned long long)ts.tv_nsec + (unsigned long long)timeout_ms*1000000ULL; ts.tv_sec += ns/1000000000ULL; ts.tv_nsec = ns%1000000000ULL; pthread_mutex_lock(&x->m); while(x->count==0){ if(timeout_ms==0){ pthread_mutex_unlock(&x->m); return false; } if(pthread_cond_timedwait(&x->c,&x->m,&ts)==ETIMEDOUT){ pthread_mutex_unlock(&x->m); return false; } } x->count--; pthread_mutex_unlock(&x->m); return true; }

os_queue_t* os_queue_create(size_t item_size, size_t capacity){ queue_t* q=(queue_t*)malloc(sizeof(queue_t)); q->isz=item_size; q->cap=capacity; q->r=q->w=q->n=0; q->buf=(uint8_t*)malloc(item_size*capacity); pthread_mutex_init(&q->m,NULL); pthread_cond_init(&q->csend,NULL); pthread_cond_init(&q->crecv,NULL); return (os_queue_t*)q; }

bool os_queue_send(os_queue_t* Q, const void* item, uint32_t timeout_ms){ queue_t* q=(queue_t*)Q; struct timespec ts; clock_gettime(CLOCK_REALTIME,&ts); unsigned long long ns=(unsigned long long)ts.tv_nsec + (unsigned long long)timeout_ms*1000000ULL; ts.tv_sec += ns/1000000000ULL; ts.tv_nsec = ns%1000000000ULL; pthread_mutex_lock(&q->m); while(q->n==q->cap){ if(timeout_ms==0){ pthread_mutex_unlock(&q->m); return false; } if(pthread_cond_timedwait(&q->csend,&q->m,&ts)==ETIMEDOUT){ pthread_mutex_unlock(&q->m); return false; } }
 memcpy(q->buf + q->w*q->isz, item, q->isz); q->w=(q->w+1)%q->cap; q->n++; pthread_cond_signal(&q->crecv); pthread_mutex_unlock(&q->m); return true; }

bool os_queue_recv(os_queue_t* Q, void* item, uint32_t timeout_ms){ queue_t* q=(queue_t*)Q; struct timespec ts; clock_gettime(CLOCK_REALTIME,&ts); unsigned long long ns=(unsigned long long)ts.tv_nsec + (unsigned long long)timeout_ms*1000000ULL; ts.tv_sec += ns/1000000000ULL; ts.tv_nsec = ns%1000000000ULL; pthread_mutex_lock(&q->m); while(q->n==0){ if(timeout_ms==0){ pthread_mutex_unlock(&q->m); return false; } if(pthread_cond_timedwait(&q->crecv,&q->m,&ts)==ETIMEDOUT){ pthread_mutex_unlock(&q->m); return false; } }
 memcpy(item, q->buf + q->r*q->isz, q->isz); q->r=(q->r+1)%q->cap; q->n--; pthread_cond_signal(&q->csend); pthread_mutex_unlock(&q->m); return true; }

static void* th_start(void* p){ void (**fn)(void*) = (void (**)(void*))p; void (*f)(void*)=fn[0]; void* arg=(void*)fn[1]; free(p); f(arg); return NULL; }

os_thread_t os_thread_create(const char* name, void (*fn)(void*), void* arg){ (void)name; pthread_t* t=(pthread_t*)malloc(sizeof(pthread_t)); void** pack=(void**)malloc(sizeof(void*)*2); pack[0]=(void*)fn; pack[1]=arg; pthread_create(t,NULL,th_start,pack); return t; }

void os_sleep_ms(uint32_t ms){ struct timespec ts; ts.tv_sec = ms/1000; ts.tv_nsec = (ms%1000)*1000000L; nanosleep(&ts,NULL); }
