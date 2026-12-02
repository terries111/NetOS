#include "../include/kernel.h"
#include "../mm/pmm.h"
#include "mmu.h"

#define MMU_TABLE_ENTRIES       512ULL
#define MMU_PAGE_SIZE           4096ULL
#define MMU_BLOCK_SIZE          0x200000ULL

#define MMU_RAM_BASE            0x40000000ULL
#define MMU_RAM_SIZE            0x20000000ULL

#define MMU_ADDRESS_MASK        0x0000FFFFFFFFF000ULL
#define MMU_L1_BLOCK_MASK       0x0000FFFFC0000000ULL
#define MMU_L2_BLOCK_MASK       0x0000FFFFFFE00000ULL

#define MMU_DESC_VALID          (1ULL << 0)
#define MMU_DESC_TABLE          (1ULL << 1)

#define MMU_ATTR_NORMAL         0
#define MMU_ATTR_DEVICE         1
#define MMU_ATTR_INDEX(x)       ((u64)(x) << 2)

#define MMU_SH_INNER            (3ULL << 8)
#define MMU_ACCESS_FLAG         (1ULL << 10)

#define MMU_PXN                 (1ULL << 53)
#define MMU_UXN                 (1ULL << 54)

static u64 l1_table[MMU_TABLE_ENTRIES]
    ALIGNED(NETOS_PAGE_SIZE);

static u64 l2_device_table[MMU_TABLE_ENTRIES]
    ALIGNED(NETOS_PAGE_SIZE);

static u64 l2_ram_table[MMU_TABLE_ENTRIES]
    ALIGNED(NETOS_PAGE_SIZE);

static bool mmu_initialized = false;


/* ============================================================
   Internal helpers
   ============================================================ */

static void mmu_zero_table(u64 *table)
{
    for (u64 i = 0; i < MMU_TABLE_ENTRIES; i++)
        table[i] = 0;
}


static u64 *mmu_table_from_descriptor(u64 descriptor)
{
    return (u64 *)(usize)(descriptor & MMU_ADDRESS_MASK);
}


static void mmu_invalidate_page(u64 virtual_address)
{
    u64 operand = virtual_address >> 12;

    __asm__ volatile (
        "dsb ishst\n"
        "tlbi vae1is, %0\n"
        "dsb ish\n"
        "isb\n"
        :
        : "r"(operand)
        : "memory"
    );
}


static u64 mmu_allocate_table(void)
{
    u64 physical_address = pmm_alloc_page();

    if (physical_address == 0)
        return 0;

    if ((physical_address & (MMU_PAGE_SIZE - 1)) != 0)
        return 0;

    /*
     * The initial identity mapping makes allocated RAM
     * directly accessible through its physical address.
     */

    u64 *table = (u64 *)(usize)physical_address;

    mmu_zero_table(table);

    return physical_address;
}


/* ============================================================
   MMU status
   ============================================================ */

bool mmu_is_enabled(void)
{
    u64 sctlr;

    __asm__ volatile (
        "mrs %0, sctlr_el1"
        : "=r"(sctlr)
    );

    return (sctlr & 1ULL) != 0;
}


/* ============================================================
   Initialize initial translation tables
   ============================================================ */

bool mmu_init(void)
{
    if (mmu_initialized || mmu_is_enabled())
        return false;

    if (((u64)(usize)l1_table & 0xFFFULL) != 0 ||
        ((u64)(usize)l2_device_table & 0xFFFULL) != 0 ||
        ((u64)(usize)l2_ram_table & 0xFFFULL) != 0)
    {
        return false;
    }

    mmu_zero_table(l1_table);
    mmu_zero_table(l2_device_table);
    mmu_zero_table(l2_ram_table);

    /* L1 index 0: device address space. */

    l1_table[0] =
        ((u64)(usize)l2_device_table & MMU_ADDRESS_MASK) |
        MMU_DESC_VALID |
        MMU_DESC_TABLE;

    /* L1 index 1: RAM address space. */

    l1_table[1] =
        ((u64)(usize)l2_ram_table & MMU_ADDRESS_MASK) |
        MMU_DESC_VALID |
        MMU_DESC_TABLE;

    /* Map device region using 2 MiB blocks. */

    for (u64 i = 0; i < MMU_TABLE_ENTRIES; i++)
    {
        u64 physical_address = i * MMU_BLOCK_SIZE;

        l2_device_table[i] =
            (physical_address & MMU_L2_BLOCK_MASK) |
            MMU_DESC_VALID |
            MMU_ATTR_INDEX(MMU_ATTR_DEVICE) |
            MMU_ACCESS_FLAG |
            MMU_PXN |
            MMU_UXN;
    }

    /* Map 512 MiB of normal RAM. */

    u64 ram_block_count =
        MMU_RAM_SIZE / MMU_BLOCK_SIZE;

    if (ram_block_count > MMU_TABLE_ENTRIES)
        return false;

    for (u64 i = 0; i < ram_block_count; i++)
    {
        u64 physical_address =
            MMU_RAM_BASE + i * MMU_BLOCK_SIZE;

        l2_ram_table[i] =
            (physical_address & MMU_L2_BLOCK_MASK) |
            MMU_DESC_VALID |
            MMU_ATTR_INDEX(MMU_ATTR_NORMAL) |
            MMU_SH_INNER |
            MMU_ACCESS_FLAG |
            MMU_UXN;
    }

    log_info("AArch64 translation tables constructed");

    /*
     * MAIR:
     * Attr0 = 0xFF: Normal write-back memory.
     * Attr1 = 0x00: Device-nGnRnE memory.
     */

    u64 mair = 0x00FFULL;

    /*
     * TCR:
     * T0SZ = 25: 39-bit lower address space.
     * T1SZ = 16: 48-bit upper address configuration.
     * EPD1 = 1: Disable TTBR1 walks.
     * TG0 = 00: 4 KiB granule.
     * TG1 = 10: 4 KiB granule.
     * IPS = 010: 40-bit physical addresses.
     */

    u64 tcr =
        25ULL |
        (16ULL << 16) |
        (1ULL << 23) |
        (1ULL << 8) |
        (1ULL << 10) |
        (3ULL << 12) |
        (2ULL << 30) |
        (2ULL << 32);

    u64 ttbr0 =
        (u64)(usize)l1_table & MMU_ADDRESS_MASK;

    log_info("Configuring AArch64 translation registers");

    __asm__ volatile (
        "msr mair_el1, %0\n"
        "msr tcr_el1, %1\n"
        "msr ttbr0_el1, %2\n"
        "dsb sy\n"
        "isb\n"
        :
        : "r"(mair), "r"(tcr), "r"(ttbr0)
        : "memory"
    );

    __asm__ volatile (
        "tlbi vmalle1\n"
        "dsb sy\n"
        "isb\n"
        :
        :
        : "memory"
    );

    u64 sctlr;

    __asm__ volatile (
        "mrs %0, sctlr_el1"
        : "=r"(sctlr)
    );

    sctlr |= 1ULL;

    __asm__ volatile (
        "dsb sy\n"
        "msr sctlr_el1, %0\n"
        "isb\n"
        :
        : "r"(sctlr)
        : "memory"
    );

    if (!mmu_is_enabled())
        return false;

    mmu_initialized = true;

    log_info("AArch64 MMU successfully enabled");

    return true;
}


/* ============================================================
   Translate virtual addresses through L1, L2 and L3
   ============================================================ */

bool mmu_translate(
    u64 virtual_address,
    u64 *physical_address
)
{
    if (!mmu_initialized || !physical_address)
        return false;

    if (virtual_address >= (1ULL << 39))
        return false;

    u64 l1_index = (virtual_address >> 30) & 0x1FFULL;
    u64 l2_index = (virtual_address >> 21) & 0x1FFULL;
    u64 l3_index = (virtual_address >> 12) & 0x1FFULL;

    u64 l1_descriptor = l1_table[l1_index];

    if (!(l1_descriptor & MMU_DESC_VALID))
        return false;

    /* L1 block descriptor. */

    if ((l1_descriptor & 3ULL) == 1ULL)
    {
        *physical_address =
            (l1_descriptor & MMU_L1_BLOCK_MASK) |
            (virtual_address & 0x3FFFFFFFULL);

        return true;
    }

    if ((l1_descriptor & 3ULL) != 3ULL)
        return false;

    u64 *l2 = mmu_table_from_descriptor(l1_descriptor);
    u64 l2_descriptor = l2[l2_index];

    if (!(l2_descriptor & MMU_DESC_VALID))
        return false;

    /* L2 block descriptor. */

    if ((l2_descriptor & 3ULL) == 1ULL)
    {
        *physical_address =
            (l2_descriptor & MMU_L2_BLOCK_MASK) |
            (virtual_address & 0x1FFFFFULL);

        return true;
    }

    if ((l2_descriptor & 3ULL) != 3ULL)
        return false;

    u64 *l3 = mmu_table_from_descriptor(l2_descriptor);
    u64 l3_descriptor = l3[l3_index];

    if ((l3_descriptor & 3ULL) != 3ULL)
        return false;

    *physical_address =
        (l3_descriptor & MMU_ADDRESS_MASK) |
        (virtual_address & 0xFFFULL);

    return true;
}


/* ============================================================
   Map one 4 KiB virtual page to a physical page
   ============================================================ */

bool mmu_map_page(
    u64 virtual_address,
    u64 physical_address
)
{
    if (!mmu_initialized)
        return false;

    if (virtual_address >= (1ULL << 39))
        return false;

    if ((virtual_address & 0xFFFULL) != 0 ||
        (physical_address & 0xFFFULL) != 0)
    {
        return false;
    }

    /* This initial implementation supports 40-bit physical addresses. */

    if (physical_address >= (1ULL << 40))
        return false;

    u64 l1_index = (virtual_address >> 30) & 0x1FFULL;
    u64 l2_index = (virtual_address >> 21) & 0x1FFULL;
    u64 l3_index = (virtual_address >> 12) & 0x1FFULL;

    u64 l1_descriptor = l1_table[l1_index];

    /* Allocate a new L2 table if the L1 entry is empty. */

    if (!(l1_descriptor & MMU_DESC_VALID))
    {
        u64 new_table = mmu_allocate_table();

        if (new_table == 0)
            return false;

        l1_descriptor =
            (new_table & MMU_ADDRESS_MASK) |
            MMU_DESC_VALID |
            MMU_DESC_TABLE;

        l1_table[l1_index] = l1_descriptor;
    }
    else if ((l1_descriptor & 3ULL) != 3ULL)
    {
        /* Do not replace an existing L1 block. */
        return false;
    }

    u64 *l2 = mmu_table_from_descriptor(l1_descriptor);
    u64 l2_descriptor = l2[l2_index];

    /* Allocate an L3 table if the L2 entry is empty. */

    if (!(l2_descriptor & MMU_DESC_VALID))
    {
        u64 new_table = mmu_allocate_table();

        if (new_table == 0)
            return false;

        l2_descriptor =
            (new_table & MMU_ADDRESS_MASK) |
            MMU_DESC_VALID |
            MMU_DESC_TABLE;

        l2[l2_index] = l2_descriptor;
    }
    else if ((l2_descriptor & 3ULL) != 3ULL)
    {
        /* Do not replace an existing 2 MiB block. */
        return false;
    }

    u64 *l3 = mmu_table_from_descriptor(l2_descriptor);

    /* Never overwrite an existing page mapping. */

    if (l3[l3_index] & MMU_DESC_VALID)
        return false;

    /*
     * Normal, inner-shareable, EL1 read/write page.
     * Execute-never at both privilege levels.
     */

    l3[l3_index] =
        (physical_address & MMU_ADDRESS_MASK) |
        MMU_DESC_VALID |
        MMU_DESC_TABLE |
        MMU_ATTR_INDEX(MMU_ATTR_NORMAL) |
        MMU_SH_INNER |
        MMU_ACCESS_FLAG |
        MMU_PXN |
        MMU_UXN;

    __asm__ volatile (
        "dsb ishst\n"
        "isb\n"
        :
        :
        : "memory"
    );

    mmu_invalidate_page(virtual_address);

    return true;
}


/* ============================================================
   Unmap one 4 KiB virtual page
   ============================================================ */

bool mmu_unmap_page(u64 virtual_address)
{
    if (!mmu_initialized)
        return false;

    if (virtual_address >= (1ULL << 39))
        return false;

    if ((virtual_address & 0xFFFULL) != 0)
        return false;

    u64 l1_index = (virtual_address >> 30) & 0x1FFULL;
    u64 l2_index = (virtual_address >> 21) & 0x1FFULL;
    u64 l3_index = (virtual_address >> 12) & 0x1FFULL;

    u64 l1_descriptor = l1_table[l1_index];

    if ((l1_descriptor & 3ULL) != 3ULL)
        return false;

    u64 *l2 = mmu_table_from_descriptor(l1_descriptor);
    u64 l2_descriptor = l2[l2_index];

    if ((l2_descriptor & 3ULL) != 3ULL)
        return false;

    u64 *l3 = mmu_table_from_descriptor(l2_descriptor);

    if ((l3[l3_index] & 3ULL) != 3ULL)
        return false;

    /* Remove the page descriptor. */

    l3[l3_index] = 0;

    __asm__ volatile (
        "dsb ishst\n"
        :
        :
        : "memory"
    );

    mmu_invalidate_page(virtual_address);

    return true;
}
