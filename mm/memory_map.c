#include "../include/kernel.h"

extern char __kernel_start[];
extern char __kernel_end[];
extern char __bss_start[];
extern char __bss_end[];

void memory_map_init(void)
{
    log_info("Kernel memory layout inspection");

#if NETOS_DEBUG

    kprintf(
        "\n[MEM] Kernel start: 0x%llx\n",
        (unsigned long long)(usize)__kernel_start
    );

    kprintf(
        "[MEM] Kernel end:   0x%llx\n",
        (unsigned long long)(usize)__kernel_end
    );

    kprintf(
        "[MEM] BSS start:    0x%llx\n",
        (unsigned long long)(usize)__bss_start
    );

    kprintf(
        "[MEM] BSS end:      0x%llx\n",
        (unsigned long long)(usize)__bss_end
    );

    u64 kernel_size =
        (u64)(__kernel_end - __kernel_start);

    kprintf(
        "[MEM] Kernel image size: %llu bytes\n",
        (unsigned long long)kernel_size
    );

#endif

    log_info("Memory layout inspection completed");
}
