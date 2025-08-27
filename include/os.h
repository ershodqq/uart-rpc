#ifndef OS_H
#define OS_H
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" { 
#endif

typedef void* os_thread_t;
typedef void* os_mutex_t;
typedef void* os_sem_t;

typedef struct os_queue_s os_queue_t;

os_mutex_t os_mutex_create(void);
void os_mutex_lock(os_mutex_t mtx);
void os_mutex_unlock(os_mutex_t mtx);

os_sem_t os_sem_create(unsigned initial);
void os_sem_give(os_sem_t s);
bool os_sem_take(os_sem_t s, uint32_t timeout_ms);

os_queue_t* os_queue_create(size_t item_size, size_t capacity);
bool os_queue_send(os_queue_t* q, const void* item, uint32_t timeout_ms);
bool os_queue_recv(os_queue_t* q, void* item, uint32_t timeout_ms);

os_thread_t os_thread_create(const char* name, void (*fn)(void*), void* arg);
void os_sleep_ms(uint32_t ms);

#ifdef __cplusplus
}
#endif

#endif
