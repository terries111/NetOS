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
void number_test(void);
void boot_status(const char *component, bool success);

/* Formatting */

void kprintf(const char *format, ...);

/* CPU diagnostics */

u64 cpu_read_mpidr(void);
u64 cpu_read_currentel(void);
u64 cpu_read_daif(void);
u64 cpu_read_counter(void);

/* Kernel management */

void string_test(void);
void atomic_test(void);
void spinlock_test(void);
void mutex_test(void);
NORETURN void kernel_main(u64 dtb_address);

/* Kernel panic and failure diagnostics */

NORETURN void kernel_panic_at(
    const char *reason,
    const char *file,
    u32 line,
    const char *function
);

/* Automatically attach source information to panic calls. */

#define kernel_panic(reason) \
    kernel_panic_at((reason), __FILE__, (u32)__LINE__, __func__)

/* Kernel assertion macros. */

#define KASSERT(condition) \
    do \
    { \
        if (!(condition)) \
        { \
            kernel_panic_at( \
                "Assertion failed: " #condition, \
                __FILE__, \
                (u32)__LINE__, \
                __func__ \
            ); \
        } \
    } while (0)

#define KASSERT_MSG(condition, message) \
    do \
    { \
        if (!(condition)) \
        { \
            kernel_panic_at( \
                (message), \
                __FILE__, \
                (u32)__LINE__, \
                __func__ \
            ); \
        } \
    } while (0)

/* Device tree */

bool fdt_validate(const void *address);
void fdt_inspect(const void *address);

/* Exceptions */

void exception_init(void);
void exception_report(u64 esr, u64 elr, u64 far);

/* Memory */

void memory_map_init(void);

#endif
