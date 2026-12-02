#include "../include/kernel.h"
#include "pmm.h"

/*
 * NetOS physical memory manager.
 *
 * Page size: 4096 bytes.
 * Maximum managed physical memory: 4 GiB.
 *
 * The allocation bitmap tracks unavailable pages.
 * The reserved bitmap tracks permanently reserved pages.
 *
 * A reserved page cannot be freed through pmm_free_page().
 */

#define PMM_MAX_MEMORY \
    (4ULL * 1024ULL * 1024ULL * 1024ULL)

#define PMM_MAX_PAGES \
    (PMM_MAX_MEMORY / NETOS_PAGE_SIZE)

#define PMM_BITMAP_BYTES \
    ((PMM_MAX_PAGES + 7ULL) / 8ULL)

/* Permanently stored inside the kernel's BSS. */

static u8 allocation_bitmap[PMM_BITMAP_BYTES];

static u8 reserved_bitmap[PMM_BITMAP_BYTES];

/* Physical memory information. */

static u64 pmm_base;
static u64 pmm_page_count;

static u64 pmm_free_pages;
static u64 pmm_reserved_pages;
static u64 pmm_allocated_pages;

static u64 pmm_search_hint;

static bool pmm_initialized = false;

/* Linker-provided kernel boundaries. */

extern char __kernel_start[];
extern char __kernel_end[];


/* ============================================================
   Bitmap operations
   ============================================================ */

static bool bitmap_get(
    const u8 *bitmap,
    u64 index
)
{
    u64 byte = index / 8ULL;
    u32 bit = (u32)(index % 8ULL);

    return (bitmap[byte] & (1U << bit)) != 0;
}


static void bitmap_set(
    u8 *bitmap,
    u64 index
)
{
    u64 byte = index / 8ULL;
    u32 bit = (u32)(index % 8ULL);

    bitmap[byte] |= (u8)(1U << bit);
}


static void bitmap_clear(
    u8 *bitmap,
    u64 index
)
{
    u64 byte = index / 8ULL;
    u32 bit = (u32)(index % 8ULL);

    bitmap[byte] &= (u8)~(1U << bit);
}


/* ============================================================
   Reserve a physical memory range
   ============================================================ */

static bool pmm_reserve_range(
    u64 address,
    u64 size
)
{
    if (size == 0)
        return true;

    if (address + size < address)
        return false;

    u64 region_end = pmm_base +
        pmm_page_count * NETOS_PAGE_SIZE;

    u64 range_end = address + size;

    /* Ignore ranges outside managed RAM. */

    if (range_end <= pmm_base ||
        address >= region_end)
    {
        return true;
    }

    /* Clip the reservation to managed RAM. */

    if (address < pmm_base)
        address = pmm_base;

    if (range_end > region_end)
        range_end = region_end;

    u64 first_page =
        (address - pmm_base) / NETOS_PAGE_SIZE;

    u64 last_page =
        (range_end - 1ULL - pmm_base) /
        NETOS_PAGE_SIZE;

    for (u64 i = first_page; i <= last_page; i++)
    {
        if (!bitmap_get(allocation_bitmap, i))
        {
            bitmap_set(allocation_bitmap, i);
            pmm_free_pages--;
        }

        if (!bitmap_get(reserved_bitmap, i))
        {
            bitmap_set(reserved_bitmap, i);
            pmm_reserved_pages++;
        }
    }

    return true;
}


/* ============================================================
   Initialize the physical memory manager
   ============================================================ */

bool pmm_init(
    const fdt_memory_info_t *memory_info,
    u64 dtb_address,
    u64 dtb_size
)
{
    if (!memory_info)
        return false;

    if (pmm_initialized)
        return false;

    if (memory_info->memory_size == 0)
        return false;

    if (memory_info->memory_base +
        memory_info->memory_size <
        memory_info->memory_base)
    {
        return false;
    }

    if (dtb_size == 0)
        return false;

    /* Align the managed memory boundaries. */

    u64 memory_start = memory_info->memory_base;

    if (memory_start >
        ~0ULL - (NETOS_PAGE_SIZE - 1ULL))
    {
        return false;
    }

    memory_start =
        (memory_start + NETOS_PAGE_SIZE - 1ULL) &
        ~(NETOS_PAGE_SIZE - 1ULL);

    u64 memory_end =
        memory_info->memory_base +
        memory_info->memory_size;

    memory_end &=
        ~(NETOS_PAGE_SIZE - 1ULL);

    if (memory_end <= memory_start)
        return false;

    u64 page_count =
        (memory_end - memory_start) /
        NETOS_PAGE_SIZE;

    if (page_count == 0 ||
        page_count > PMM_MAX_PAGES)
    {
        return false;
    }

    /* Initialize allocator state. */

    pmm_base = memory_start;
    pmm_page_count = page_count;

    pmm_free_pages = 0;
    pmm_reserved_pages = 0;
    pmm_allocated_pages = 0;

    pmm_search_hint = 0;

    /*
     * Begin with every bitmap bit set.
     * This makes pages unavailable by default.
     */

    for (u64 i = 0; i < PMM_BITMAP_BYTES; i++)
    {
        allocation_bitmap[i] = 0xFF;
        reserved_bitmap[i] = 0xFF;
    }

    /*
     * Mark actual physical RAM pages as available.
     * Bits beyond page_count remain unavailable.
     */

    for (u64 i = 0; i < pmm_page_count; i++)
    {
        bitmap_clear(allocation_bitmap, i);
        bitmap_clear(reserved_bitmap, i);

        pmm_free_pages++;
    }

    log_info("Physical page allocator initializing");

    /* Reserve the kernel image, including allocator bitmaps. */

    u64 kernel_start =
        (u64)(usize)__kernel_start;

    u64 kernel_end =
        (u64)(usize)__kernel_end;

    u64 managed_end =
        pmm_base + pmm_page_count * NETOS_PAGE_SIZE;

    if (kernel_end <= kernel_start ||
        kernel_start < pmm_base ||
        kernel_end > managed_end)
    {
        return false;
    }

    /* Reserve all RAM below the kernel load address. */

    if (!pmm_reserve_range(
            pmm_base,
            kernel_start - pmm_base))
    {
        return false;
    }

    /* Reserve the kernel image, including allocator bitmaps. */

    if (!pmm_reserve_range(
            kernel_start,
            kernel_end - kernel_start))
    {
        return false;
    }

    /* Reserve the complete device-tree blob. */

    if (!pmm_reserve_range(dtb_address, dtb_size))
        return false;

    /* Reserve all FDT memory reservation entries. */

    if (memory_info->reservation_count >
        FDT_MAX_RESERVATIONS)
    {
        return false;
    }

    for (u32 i = 0;
         i < memory_info->reservation_count;
         i++)
    {
        if (!pmm_reserve_range(
                memory_info->reservations[i].address,
                memory_info->reservations[i].size))
        {
            return false;
        }
    }

    pmm_initialized = true;

    log_info("Physical page allocator initialized");

    return true;
}


/* ============================================================
   Allocate one physical page
   ============================================================ */

u64 pmm_alloc_page(void)
{
    if (!pmm_initialized)
        return 0;

    if (pmm_free_pages == 0)
        return 0;

    /*
     * Search from the current hint, then wrap around.
     */

    for (u32 pass = 0; pass < 2; pass++)
    {
        u64 start = (pass == 0) ?
            pmm_search_hint : 0;

        u64 end = (pass == 0) ?
            pmm_page_count : pmm_search_hint;

        for (u64 i = start; i < end; i++)
        {
            if (!bitmap_get(allocation_bitmap, i))
            {
                bitmap_set(allocation_bitmap, i);

                pmm_free_pages--;
                pmm_allocated_pages++;

                pmm_search_hint = i + 1;

                if (pmm_search_hint >= pmm_page_count)
                    pmm_search_hint = 0;

                return pmm_base +
                    i * NETOS_PAGE_SIZE;
            }
        }
    }

    return 0;
}


/* ============================================================
   Free a previously allocated physical page
   ============================================================ */

bool pmm_free_page(u64 address)
{
    if (!pmm_initialized)
        return false;

    /* Physical page addresses must be aligned. */

    if (address % NETOS_PAGE_SIZE != 0)
        return false;

    if (address < pmm_base)
        return false;

    u64 offset = address - pmm_base;

    u64 index = offset / NETOS_PAGE_SIZE;

    if (index >= pmm_page_count)
        return false;

    /* Never free permanently reserved pages. */

    if (bitmap_get(reserved_bitmap, index))
        return false;

    /* Reject pages that are already free. */

    if (!bitmap_get(allocation_bitmap, index))
        return false;

    bitmap_clear(allocation_bitmap, index);

    pmm_free_pages++;
    pmm_allocated_pages--;

    if (index < pmm_search_hint)
        pmm_search_hint = index;

    return true;
}


/* ============================================================
   Retrieve memory statistics
   ============================================================ */

void pmm_get_stats(pmm_stats_t *stats)
{
    if (!stats)
        return;

    stats->total_pages = pmm_page_count;
    stats->free_pages = pmm_free_pages;
    stats->reserved_pages = pmm_reserved_pages;
    stats->allocated_pages = pmm_allocated_pages;
}
