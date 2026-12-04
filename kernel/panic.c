#include "../include/kernel.h"

NORETURN void kernel_panic_at(
    const char *reason,
    const char *file,
    u32 line,
    const char *function
)
{
    /* Disable all exception classes. */

    __asm__ volatile(
        "msr daifset, #0xf"
        ::: "memory"
    );

    /* Print panic header. */

    uart_puts("\n");
    uart_puts("========================================\n");
    uart_puts("          NETOS KERNEL PANIC\n");
    uart_puts("========================================\n");

    /* Print critical failure information. */

    log_critical("Kernel encountered an unrecoverable error");

    uart_puts("\nReason: ");
    uart_puts(reason ? reason : "Unknown");
    uart_puts("\n");

    /* Print source location when available. */

    if (file != NULL)
    {
        uart_puts("File: ");
        uart_puts(file);
        uart_puts("\n");
    }

    if (line != 0)
    {
        kprintf("Line: %u\n", (unsigned int)line);
    }

    if (function != NULL)
    {
        uart_puts("Function: ");
        uart_puts(function);
        uart_puts("\n");
    }

    /* Halt the system. */

    uart_puts("\nSystem halted.\n");
    uart_puts("========================================\n");

    while (1)
    {
        __asm__ volatile("wfi");
    }
}
