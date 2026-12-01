#include "../include/kernel.h"

NORETURN void kernel_main(u64 dtb_address)
{
    /* Initialize serial hardware first */
    uart_init();
    log_init();

    uart_puts("\n");
    uart_puts("============================================\n");
    uart_puts("       NetOS - Original ARM64 Operating System\n");
    uart_puts("============================================\n");

    log_info("NetOS kernel entry reached");

    kprintf("Version: %s\n", NETOS_VERSION);
    kprintf("Architecture: %s\n", NETOS_ARCH);
    kprintf("Codename: %s\n", NETOS_CODENAME);

    /* CPU diagnostics */
    log_info("Inspecting processor");

    u64 current_el = cpu_read_currentel() >> 2;
    u64 mpidr = cpu_read_mpidr();
    u64 daif = cpu_read_daif();
    u64 counter = cpu_read_counter();

    kprintf("Current exception level: EL%llu\n",
            (unsigned long long)current_el);

    kprintf("Processor identifier: 0x%llx\n",
            (unsigned long long)mpidr);

    kprintf("Interrupt mask register: 0x%llx\n",
            (unsigned long long)daif);

    kprintf("Architectural timer counter: %llu\n",
            (unsigned long long)counter);

    if (current_el != 1)
        kernel_panic("Kernel failed to enter EL1");

    log_info("Processor initialization verified");

    /* Exception subsystem */
    exception_init();

    /* Inspect the device tree */
    log_info("Inspecting virtual hardware");

    kprintf("Device tree address: 0x%llx\n",
            (unsigned long long)dtb_address);

    if (!fdt_validate((const void *)dtb_address))
    {
        kernel_panic("Invalid or missing device tree");
    }

    fdt_inspect((const void *)dtb_address);

    /* Inspect the kernel's memory layout */
    memory_map_init();

    /* Initialization complete */
    uart_puts("\n");
    uart_puts("============================================\n");
    log_info("NetOS initialization completed");
    log_info("Kernel is operational");
    uart_puts("============================================\n");

    /* Temporary kernel idle loop */
    while (1)
    {
        __asm__ volatile ("wfi");
    }
}
