#include "../include/kernel.h"

NORETURN void kernel_panic(const char *reason)
{
    __asm__ volatile ("msr daifset, #0xf");

    uart_puts("\n");
    uart_puts("========================================\n");
    uart_puts("             NETOS PANIC\n");
    uart_puts("========================================\n");

    log_critical("Kernel encountered an unrecoverable error");

    uart_puts("Reason: ");
    uart_puts(reason ? reason : "Unknown");
    uart_puts("\n");

    uart_puts("System halted.\n");

    while (1)
    {
        __asm__ volatile ("wfi");
    }
}
