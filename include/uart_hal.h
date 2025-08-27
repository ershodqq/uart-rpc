#ifndef UART_HAL_H
#define UART_HAL_H
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

bool uart_init(void);
size_t uart_write(const uint8_t* data, size_t len);
size_t uart_read(uint8_t* byte, uint32_t timeout_ms);

#endif
