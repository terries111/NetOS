#include "../include/kernel.h"
#include "../drivers/interrupt/gicv2.h"
#include "../drivers/interrupt/interrupt.h"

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
void irq_handler(void)
{
    u32 acknowledge_token =
        gicv2_acknowledge_interrupt();

    u32 interrupt_id = acknowledge_token & 0x3FF;

    /* Interrupt IDs 1020–1023 are spurious. */

    if (interrupt_id >= 1020)
        return;

    /* Call the registered interrupt handler. */

    interrupt_dispatch(interrupt_id);

    /* Ensure interrupt handling completes before EOI. */

    __asm__ volatile("dsb sy" ::: "memory");

    gicv2_end_interrupt(acknowledge_token);
}
