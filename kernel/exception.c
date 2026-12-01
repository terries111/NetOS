#include "../include/kernel.h"

void exception_init(void)
{
    log_info("Exception handling infrastructure installed");
}

NORETURN void exception_report(u64 esr, u64 elr, u64 far)
{
    __asm__ volatile ("msr daifset, #0xf");

    uart_puts("\n");
    uart_puts("========== CPU EXCEPTION ==========\n");

    kprintf("ESR_EL1: 0x%llx\n", (unsigned long long)esr);
    kprintf("ELR_EL1: 0x%llx\n", (unsigned long long)elr);
    kprintf("FAR_EL1: 0x%llx\n", (unsigned long long)far);

    kernel_panic("Unhandled processor exception");
}
