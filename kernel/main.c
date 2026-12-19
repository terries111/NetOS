#include "../drivers/interrupt/interrupt.h"
#include "../include/kernel.h"
#include "../devicetree/fdt.h"
#include "../mm/pmm.h"
#include "../mm/mmu.h"
#include "../mm/heap.h"
#include "../drivers/interrupt/gicv2.h"
#include "../drivers/timer/timer.h"
#include "../include/string.h"
static void print_uptime_number(u64 value)
{
    if (value < 10)
        uart_putc('0');

    kprintf("%llu", (unsigned long long)value);
}

static void print_uptime_status(u64 uptime_seconds)
{
    u64 hours = uptime_seconds / 3600;
    u64 minutes = (uptime_seconds % 3600) / 60;
    u64 seconds = uptime_seconds % 60;

    uart_puts("\rNETOS | AArch64                         UP ");

    print_uptime_number(hours);
    uart_putc(':');

    print_uptime_number(minutes);
    uart_putc(':');

    print_uptime_number(seconds);

    uart_puts("   ");
}
NORETURN void kernel_main(u64 dtb_address)
{
    /* ========================================================
       1. Initialize serial hardware and logging
       ======================================================== */

    uart_init();
    log_init();

    uart_puts("\n");
    uart_puts("\x1b[1;36mNETOS\x1b[0m\n");
    uart_puts("AArch64 Operating System\n");
    uart_puts("----------------------------------------\n");

    kprintf("Version %s | %s | %s\n\n",
            NETOS_VERSION,
            NETOS_ARCH,
            NETOS_CODENAME);

    /* ========================================================
       2. CPU diagnostics
       ======================================================== */

    boot_status("Processor initialization", true);

u64 current_el = cpu_read_currentel() >> 2;

#if NETOS_DEBUG
    u64 mpidr = cpu_read_mpidr();
    u64 daif = cpu_read_daif();
    u64 counter = cpu_read_counter();
#endif

#if NETOS_DEBUG

    kprintf("Current exception level: EL%llu\n",
            (unsigned long long)current_el);

    kprintf("Processor identifier: 0x%llx\n",
            (unsigned long long)mpidr);

    kprintf("Interrupt mask register: 0x%llx\n",
            (unsigned long long)daif);

    kprintf("Architectural timer counter: %llu\n",
            (unsigned long long)counter);

#endif

    if (current_el != 1)
        kernel_panic("Kernel failed to enter EL1");

    boot_status("Processor verification", true);

    /* ========================================================
       3. Initialize exception handling
       ======================================================== */

    exception_init();

    /* ========================================================
       4. Validate and inspect the device tree
       ======================================================== */

    boot_status("Device tree discovery", true);
#if NETOS_DEBUG
    kprintf("Device tree address: 0x%llx\n",
            (unsigned long long)dtb_address);
#endif
    if (!fdt_validate((const void *)dtb_address))
    {
        kernel_panic("Invalid or missing device tree");
    }

#if NETOS_DEBUG
    fdt_inspect((const void *)dtb_address);
#endif

    /* ========================================================
       5. Discover physical memory
       ======================================================== */

    boot_status("Physical memory discovery", true);

    fdt_memory_info_t memory_info;

    if (!fdt_get_memory_info(
            (const void *)dtb_address,
            &memory_info))
    {
        kernel_panic("Physical memory discovery failed");
    }

    /* ========================================================
       5A. Discover GICv2 hardware
       ======================================================== */

    log_info("Discovering GICv2 interrupt controller");

    fdt_device_info_t gic_info;

    if (!fdt_get_device_info(
            (const void *)dtb_address,
            "arm,cortex-a15-gic",
            &gic_info))
    {
        kernel_panic("GICv2 device discovery failed");
    }

    if (gic_info.reg_count < 2)
    {
        kernel_panic("GICv2 register regions missing");
    }

#if NETOS_DEBUG

    kprintf(
        "[GIC] Distributor: 0x%llx, size: 0x%llx\n",
        (unsigned long long)gic_info.regs[0].address,
        (unsigned long long)gic_info.regs[0].size
    );

    kprintf(
        "[GIC] CPU interface: 0x%llx, size: 0x%llx\n",
        (unsigned long long)gic_info.regs[1].address,
        (unsigned long long)gic_info.regs[1].size
    );
#endif

    #if NETOS_DEBUG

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

    boot_status("Physical memory discovery complete", true);

    #endif

    boot_status("Physical memory manager", true);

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

    boot_status("Physical page allocation tests", true);

#if NETOS_DEBUG

    /* Display physical memory statistics. */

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

#endif


    /* ========================================================
       6. Inspect kernel memory layout
       ======================================================== */

    memory_map_init();

    /* ========================================================
       7. Initialize AArch64 virtual memory
       ======================================================== */

    boot_status("Virtual memory initialization", true);

    if (!mmu_init())
        kernel_panic("AArch64 MMU initialization failed");

    if (!mmu_is_enabled())
        kernel_panic("AArch64 MMU is not enabled");
    /* ========================================================
       7A. Initialize GICv2 interrupt controller
       ======================================================== */

    boot_status("Interrupt controller", true);

    if (!gicv2_init(
            gic_info.regs[0].address,
            gic_info.regs[1].address))
    {
        kernel_panic("GICv2 initialization failed");
    }
    interrupt_init();
    log_info("Initializing ARM generic timer");

    if (!timer_init())
        kernel_panic("Timer initialization failed");

    if (!gicv2_enable_interrupt(TIMER_INTERRUPT_ID))
        kernel_panic("Timer GIC interrupt enable failed");

    log_info("ARM generic timer initialized");

    log_info("GICv2 initialization completed");

    /* ========================================================
       8. Test virtual-to-physical address translation
       ======================================================== */

    log_info("Testing virtual address translation");

    u64 kernel_virtual =
        (u64)(usize)kernel_main;

    u64 kernel_physical = 0;
    u64 uart_physical = 0;
    u64 dtb_physical = 0;

    if (!mmu_translate(kernel_virtual, &kernel_physical))
        kernel_panic("Kernel address translation failed");

    if (kernel_physical != kernel_virtual)
        kernel_panic("Kernel identity mapping failed");

    if (!mmu_translate(0x09000000ULL, &uart_physical))
        kernel_panic("UART address translation failed");

    if (uart_physical != 0x09000000ULL)
        kernel_panic("UART identity mapping failed");

    if (!mmu_translate(dtb_address, &dtb_physical))
        kernel_panic("Device tree address translation failed");

    if (dtb_physical != dtb_address)
        kernel_panic("Device tree identity mapping failed");

    boot_status("Virtual address translation", true);

    /* ========================================================
       Dynamic 4 KiB page mapping tests
       ======================================================== */

    log_info("Testing dynamic 4 KiB page mapping");

    const u64 test_virtual_address = 0x80000000ULL;

    u64 test_physical_address = pmm_alloc_page();

    if (test_physical_address == 0)
        kernel_panic("Unable to allocate MMU test page");

    if (!mmu_map_page(
            test_virtual_address,
            test_physical_address))
    {
        pmm_free_page(test_physical_address);
        kernel_panic("Unable to map 4 KiB test page");
    }

    u64 mapped_physical_address = 0;

    if (!mmu_translate(
            test_virtual_address,
            &mapped_physical_address))
    {
        kernel_panic("Dynamic page translation failed");
    }

    if (mapped_physical_address != test_physical_address)
        kernel_panic("Dynamic page physical address mismatch");

    /* Test rejection of invalid mapping operations. */

    log_info("Testing MMU invalid mapping rejection");

    if (mmu_map_page(test_virtual_address, test_physical_address))
        kernel_panic("MMU accepted a duplicate mapping");

    if (mmu_map_page(test_virtual_address + 1, test_physical_address))
        kernel_panic("MMU accepted an unaligned virtual address");

    if (mmu_map_page(test_virtual_address, test_physical_address + 1))
        kernel_panic("MMU accepted an unaligned physical address");

    if (mmu_map_page(1ULL << 39, test_physical_address))
        kernel_panic("MMU accepted an out-of-range virtual address");

    if (mmu_unmap_page(test_virtual_address + 4096))
        kernel_panic("MMU unmapped a nonexistent page");

    log_info("MMU invalid mapping rejection tests passed");

    /* Verify that the virtual and physical aliases share memory. */

    volatile u64 *virtual_test =
        (volatile u64 *)(usize)test_virtual_address;

    volatile u64 *physical_test =
        (volatile u64 *)(usize)test_physical_address;

    *virtual_test = 0x4E65744F534D4D55ULL;

    if (*physical_test != 0x4E65744F534D4D55ULL)
        kernel_panic("Virtual page memory test failed");

    if (!mmu_unmap_page(test_virtual_address))
        kernel_panic("Unable to unmap test page");

    if (mmu_translate(
            test_virtual_address,
            &mapped_physical_address))
    {
        kernel_panic("Unmapped virtual address still translates");
    }

    if (!pmm_free_page(test_physical_address))
        kernel_panic("Unable to free MMU test page");

    log_info("Dynamic 4 KiB page mapping tests passed");
    /* ========================================================
       10. Initialize dynamic kernel heap
       ======================================================== */

    log_info("Initializing kernel heap");
if (!heap_init())
    kernel_panic("Kernel heap initialization failed");

boot_status("Kernel heap initialization", true);

/* Temporary assertion test. */

string_test();
number_test();
atomic_test();
spinlock_test();
mutex_test();

#if NETOS_DEBUG

    heap_stats_t heap_stats;
    heap_get_stats(&heap_stats);

    kprintf("[HEAP] Initialized successfully\n");
    kprintf("[HEAP] Initial capacity: %llu bytes\n",
            (unsigned long long)heap_stats.total_bytes);

    kprintf("[HEAP] Free memory: %llu bytes\n",
            (unsigned long long)heap_stats.free_bytes);

#endif

#if NETOS_DEBUG

    kprintf("[MMU] MMU enabled: YES\n");

    kprintf("[MMU] Kernel virtual:  0x%llx\n",
            (unsigned long long)kernel_virtual);

    kprintf("[MMU] Kernel physical: 0x%llx\n",
            (unsigned long long)kernel_physical);

    kprintf("[MMU] UART physical:   0x%llx\n",
            (unsigned long long)uart_physical);

    kprintf("[MMU] DTB physical:    0x%llx\n",
            (unsigned long long)dtb_physical);

    kprintf("[MMU] Page granule:    4096 bytes\n");
    kprintf("[MMU] VA width:        39 bits\n");
    kprintf("[MMU] Block size:      2 MiB\n");

#endif

    /* ========================================================
C       11. Test dynamic heap allocation
       ======================================================== */

    log_info("Testing heap allocation");

    /* Test 1: Basic allocation */

    u64 *heap_test_a = (u64 *)kmalloc(sizeof(u64));

    if (heap_test_a == NULL)
        kernel_panic("Heap allocation failed");

    *heap_test_a = 0x4E45544F53ULL;

    if (*heap_test_a != 0x4E45544F53ULL)
        kernel_panic("Heap memory read/write test failed");

    /* Test 2: Zero-initialized allocation */

    u64 *heap_test_b = (u64 *)kcalloc(8, sizeof(u64));

    if (heap_test_b == NULL)
        kernel_panic("Heap calloc failed");

    for (u32 i = 0; i < 8; i++)
    {
        if (heap_test_b[i] != 0)
            kernel_panic("Heap calloc zeroing failed");
    }

    /* Test 3: Resize allocation */

    u64 *heap_test_c = (u64 *)kmalloc(16);

    if (heap_test_c == NULL)
        kernel_panic("Heap test allocation failed");

    heap_test_c[0] = 0x12345678ULL;
    heap_test_c[1] = 0xABCDEFULL;

    u64 *heap_test_resized =
        (u64 *)krealloc(heap_test_c, 128);

    if (heap_test_resized == NULL)
        kernel_panic("Heap realloc failed");

    if (heap_test_resized[0] != 0x12345678ULL ||
        heap_test_resized[1] != 0xABCDEFULL)
    {
        kernel_panic("Heap realloc data preservation failed");
    }

    /* Test 4: Free allocations */

    if (!kfree(heap_test_a))
        kernel_panic("Heap free A failed");

    if (!kfree(heap_test_b))
        kernel_panic("Heap free B failed");

    if (!kfree(heap_test_resized))
        kernel_panic("Heap free C failed");

    /* Reject a duplicate free. */

    if (kfree(heap_test_a))
        kernel_panic("Heap accepted duplicate free");

    /* Test 5: Reuse freed memory */

    void *heap_test_reuse = kmalloc(8);

    if (heap_test_reuse == NULL)
        kernel_panic("Heap memory reuse failed");

    if (!kfree(heap_test_reuse))
        kernel_panic("Heap reuse cleanup failed");

#if NETOS_DEBUG

    heap_stats_t final_heap_stats;
    heap_get_stats(&final_heap_stats);

    kprintf("[HEAP] Total capacity: %llu bytes\n",
            (unsigned long long)final_heap_stats.total_bytes);

    kprintf("[HEAP] Free bytes: %llu\n",
            (unsigned long long)final_heap_stats.free_bytes);

    kprintf("[HEAP] Allocated blocks: %llu\n",
            (unsigned long long)final_heap_stats.allocated_blocks);

    kprintf("[HEAP] Free blocks: %llu\n",
            (unsigned long long)final_heap_stats.free_blocks);

#endif
    boot_status("Heap allocation tests", true);

    /* ========================================================
       9. Complete kernel initialization
       ======================================================== */

    uart_puts("\n");
    uart_puts("============================================\n");

    boot_status("Kernel runtime utilities", true);
    uart_puts("\nNetOS is ready.\n");

    uart_puts("============================================\n");


    /* ========================================================
       9. Enable IRQs and report system uptime
       ======================================================== */

    log_info("Enabling CPU IRQ exceptions");

    /* Unmask IRQ exceptions (DAIF.I). */

    __asm__ volatile(
        "msr daifclr, #2"
        ::: "memory"
    );

    log_info("CPU IRQ exceptions enabled");

#if NETOS_DEBUG
    timer_debug();
    gicv2_debug();
#endif

    /* Persistent system uptime display. */

    u64 uptime_seconds = timer_get_uptime_seconds();
    u64 last_reported_second = uptime_seconds;

    print_uptime_status(uptime_seconds);

    while (1)
    {
        uptime_seconds = timer_get_uptime_seconds();

        if (uptime_seconds != last_reported_second)
        {
            last_reported_second = uptime_seconds;
            print_uptime_status(uptime_seconds);
        }

        __asm__ volatile("wfi");
    }
}
