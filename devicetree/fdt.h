#ifndef NETOS_FDT_H
#define NETOS_FDT_H

#include "../include/types.h"

#define FDT_MAGIC       0xD00DFEEDU

#define FDT_BEGIN_NODE  1U
#define FDT_END_NODE    2U
#define FDT_PROP        3U
#define FDT_NOP         4U
#define FDT_END         9U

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

bool fdt_validate(const void *address);
void fdt_inspect(const void *address);

#endif
