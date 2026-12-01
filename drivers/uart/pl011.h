#ifndef NETOS_PL011_H
#define NETOS_PL011_H

#include "../../include/types.h"

void uart_init(void);
void uart_putc(char c);
void uart_puts(const char *str);
char uart_getc(void);
bool uart_rx_ready(void);

#endif
