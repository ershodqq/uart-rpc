#include "os.h"
#ifdef USE_FREERTOS
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

os_mutex_t os_mutex_create(void){ return (os_mutex_t)xSemaphoreCreateMutex(); }
void os_mutex_lock(os_mutex_t m){ xSemaphoreTake((SemaphoreHandle_t)m, portMAX_DELAY); }
void os_mutex_unlock(os_mutex_t m){ xSemaphoreGive((SemaphoreHandle_t)m); }

os_sem_t os_sem_create(unsigned initial){ SemaphoreHandle_t s=xSemaphoreCreateBinary(); if(initial) xSemaphoreGive(s); return (os_sem_t)s; }
void os_sem_give(os_sem_t s){ xSemaphoreGive((SemaphoreHandle_t)s); }
bool os_sem_take(os_sem_t s, uint32_t timeout_ms){ TickType_t t = timeout_ms==0?0:pdMS_TO_TICKS(timeout_ms); return xSemaphoreTake((SemaphoreHandle_t)s, t)==pdTRUE; }

os_queue_t* os_queue_create(size_t item_size, size_t capacity){ return (os_queue_t*)xQueueCreate((UBaseType_t)capacity,(UBaseType_t)item_size); }
bool os_queue_send(os_queue_t* q, const void* item, uint32_t timeout_ms){ return xQueueSend((QueueHandle_t)q, item, pdMS_TO_TICKS(timeout_ms))==pdPASS; }
bool os_queue_recv(os_queue_t* q, void* item, uint32_t timeout_ms){ return xQueueReceive((QueueHandle_t)q, item, pdMS_TO_TICKS(timeout_ms))==pdPASS; }

static void th_tramp(void* arg){ void (**fn)(void*)=(void(**)(void*))arg; void (*f)(void*)=fn[0]; void* a=(void*)fn[1]; vPortFree(arg); f(a); vTaskDelete(NULL); }

os_thread_t os_thread_create(const char* name, void (*fn)(void*), void* arg){ void** pack=pvPortMalloc(sizeof(void*)*2); pack[0]=(void*)fn; pack[1]=arg; xTaskCreate(th_tramp,name,1024,pack,1,NULL); return NULL; }

void os_sleep_ms(uint32_t ms){ vTaskDelay(pdMS_TO_TICKS(ms)); }

#endif
