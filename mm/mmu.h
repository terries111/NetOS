#ifndef NETOS_MMU_H
#define NETOS_MMU_H

#include "../include/types.h"

bool mmu_init(void);
bool mmu_is_enabled(void);

bool mmu_translate(u64 virtual_address, u64 *physical_address);

bool mmu_map_page(u64 virtual_address, u64 physical_address);
bool mmu_unmap_page(u64 virtual_address);

#endif
