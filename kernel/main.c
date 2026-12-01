
#include "../include/kernel.h"
#include "../devicetree/fdt.h"

NORETURN void kernel_main(u64 dtb_address)
{
    /* ========================================================
       1. Initialize serial hardware and logging
       ======================================================== */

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

    /* ========================================================
       2. CPU diagnostics
       ======================================================== */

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

    /* ========================================================
       3. Initialize exception handling
       ======================================================== */

    exception_init();

    /* ========================================================
       4. Validate and inspect the device tree
       ======================================================== */

    log_info("Inspecting virtual hardware");

    kprintf("Device tree address: 0x%llx\n",
            (unsigned long long)dtb_address);

    if (!fdt_validate((const void *)dtb_address))
    {
        kernel_panic("Invalid or missing device tree");
    }

    fdt_inspect((const void *)dtb_address);

    /* ========================================================
       5. Discover physical memory
       ======================================================== */

    log_info("Discovering physical memory");

    fdt_memory_info_t memory_info;

    if (!fdt_get_memory_info(
            (const void *)dtb_address,
            &memory_info))
    {
        kernel_panic("Physical memory discovery failed");
    }

    u64 memory_end =
        memory_info.memory_base + memory_info.memory_size;

    kprintf(
        "[MEM] Physical RAM base: 0x%llx\n",
        (unsigned long long)memory_info.memory_base
    );

    kprintf(
        "[MEM] Physical RAM size: %llu bytes\n",
        (unsigned long long)memory_info.memory_size
    );

    kprintf(
        "[MEM] Physical RAM end:  0x%llx\n",
        (unsigned long long)memory_end
    );

    kprintf(
        "[MEM] FDT reservations: %u\n",
        memory_info.reservation_count
    );

    for (u32 i = 0; i < memory_info.reservation_count; i++)
    {
        kprintf(
            "[MEM] Reserved region %u: base=0x%llx size=%llu\n",
            i,
            (unsigned long long)memory_info.reservations[i].address,
            (unsigned long long)memory_info.reservations[i].size
        );
    }

    log_info("Physical memory discovery completed");

    /* ========================================================
       6. Inspect kernel memory layout
       ======================================================== */

    memory_map_init();

    /* ========================================================
       7. Complete kernel initialization
       ======================================================== */

    uart_puts("\n");
    uart_puts("============================================\n");

    log_info("NetOS initialization completed");
    log_info("Kernel is operational");

    uart_puts("============================================\n");

    /* ========================================================
       8. Temporary kernel idle loop
       ======================================================== */

    while (1)
    {
        __asm__ volatile ("wfi");
    }
}
