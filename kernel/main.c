
#include "../include/kernel.h"
#include "../devicetree/fdt.h"
#include "../mm/pmm.h"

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

    /* Initialize physical page allocator */

    log_info("Initializing physical memory manager");

    u32 dtb_size =
        fdt_get_total_size((const void *)dtb_address);

    if (dtb_size == 0)
        kernel_panic("Unable to determine device tree size");

    if (!pmm_init(
            &memory_info,
            dtb_address,
            dtb_size))
    {
        kernel_panic("Physical memory manager initialization failed");
    }

    /* Test physical page allocation */

    log_info("Testing physical page allocator");

    u64 test_page_a = pmm_alloc_page();
    u64 test_page_b = pmm_alloc_page();
    u64 test_page_c = pmm_alloc_page();

    if (test_page_a == 0 ||
        test_page_b == 0 ||
        test_page_c == 0)
    {
        kernel_panic("Physical page allocation test failed");
    }

    if (test_page_a == test_page_b ||
        test_page_a == test_page_c ||
        test_page_b == test_page_c)
    {
        kernel_panic("Allocator returned duplicate pages");
    }

    if (!pmm_free_page(test_page_a))
        kernel_panic("Physical page deallocation failed");

    if (pmm_free_page(test_page_a))
        kernel_panic("Allocator accepted a duplicate free");

    if (!pmm_free_page(test_page_b) ||
        !pmm_free_page(test_page_c))
    {
        kernel_panic("Physical page deallocation failed");
    }

    log_info("Physical page allocation tests passed");

    /* Display memory statistics */

    pmm_stats_t pmm_stats;
    pmm_get_stats(&pmm_stats);

    kprintf("[PMM] Total pages:     %llu\n",
            (unsigned long long)pmm_stats.total_pages);

    kprintf("[PMM] Free pages:      %llu\n",
            (unsigned long long)pmm_stats.free_pages);

    kprintf("[PMM] Reserved pages:  %llu\n",
            (unsigned long long)pmm_stats.reserved_pages);

    kprintf("[PMM] Allocated pages: %llu\n",
            (unsigned long long)pmm_stats.allocated_pages);

    kprintf("[PMM] Page size:       %u bytes\n",
            NETOS_PAGE_SIZE);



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
