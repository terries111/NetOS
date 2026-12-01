#ifndef NETOS_KERNEL_H
#define NETOS_KERNEL_H

#include "types.h"
#include "config.h"

/* UART subsystem */

void uart_init(void);
void uart_putc(char c);
void uart_puts(const char *str);
char uart_getc(void);
bool uart_rx_ready(void);

/* Logging subsystem */

void log_init(void);
void log_info(const char *message);
void log_debug(const char *message);
void log_warn(const char *message);
void log_error(const char *message);
void log_critical(const char *message);

/* Formatting */

void kprintf(const char *format, ...);

/* CPU diagnostics */

u64 cpu_read_mpidr(void);
u64 cpu_read_currentel(void);
u64 cpu_read_daif(void);
u64 cpu_read_counter(void);

/* Kernel management */

NORETURN void kernel_main(u64 dtb_address);
NORETURN void kernel_panic(const char *reason);

/* Device tree */

bool fdt_validate(const void *address);
void fdt_inspect(const void *address);

/* Exceptions */

void exception_init(void);
void exception_report(u64 esr, u64 elr, u64 far);

/* Memory */

void memory_map_init(void);

#endif
