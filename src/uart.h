#ifndef UART_H
#define UART_H

#include <stdint.h>

void uart_init();
void uart_half_duplex_init();
void uart_write(uint8_t *buf, uint32_t len);

#endif // UART_H
