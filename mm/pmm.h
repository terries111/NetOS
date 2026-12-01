#ifndef NETOS_PMM_H
#define NETOS_PMM_H

#include "../devicetree/fdt.h"

typedef struct
{
    u64 total_pages;
    u64 free_pages;
    u64 reserved_pages;
    u64 allocated_pages;
} pmm_stats_t;

bool pmm_init(
    const fdt_memory_info_t *memory_info,
    u64 dtb_address,
    u64 dtb_size
);

u64 pmm_alloc_page(void);

bool pmm_free_page(u64 address);

void pmm_get_stats(pmm_stats_t *stats);

#endif
