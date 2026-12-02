#ifndef NETOS_FDT_H
#define NETOS_FDT_H

#include "../include/types.h"

#define FDT_MAGIC               0xD00DFEEDU

#define FDT_BEGIN_NODE          1U
#define FDT_END_NODE            2U
#define FDT_PROP                3U
#define FDT_NOP                 4U
#define FDT_END                 9U

#define FDT_MAX_RESERVATIONS    16U

typedef struct
{
    u32 magic;
    u32 totalsize;
    u32 off_dt_struct;
    u32 off_dt_strings;
    u32 off_mem_rsvmap;
    u32 version;
    u32 last_comp_version;
    u32 boot_cpuid_phys;
    u32 size_dt_strings;
    u32 size_dt_struct;
} fdt_header_t;

typedef struct
{
    u64 address;
    u64 size;
} fdt_reservation_t;

typedef struct
{
    u64 memory_base;
    u64 memory_size;

    u32 reservation_count;

    fdt_reservation_t reservations[FDT_MAX_RESERVATIONS];

} fdt_memory_info_t;
#define FDT_MAX_REGIONS 8U

typedef struct
{
    u64 address;
    u64 size;
} fdt_reg_t;

typedef struct
{
    u32 reg_count;
    fdt_reg_t regs[FDT_MAX_REGIONS];
} fdt_device_info_t;

u32 fdt_get_total_size(const void *address);

bool fdt_validate(const void *address);

bool fdt_get_memory_info(
    const void *address,
    fdt_memory_info_t *info
);

bool fdt_get_device_info(
    const void *address,
    const char *compatible,
    fdt_device_info_t *info
);
void fdt_inspect(const void *address);

#endif
