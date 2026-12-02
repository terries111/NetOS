#include "../include/types.h"
#include "../include/config.h"
#include "heap.h"
#include "pmm.h"
#include "mmu.h"

#define HEAP_BASE       0x80001000ULL
#define HEAP_MAX_SIZE   (16ULL * 1024ULL * 1024ULL)
#define HEAP_ALIGNMENT  16ULL
#define HEAP_MAGIC      0x4E45544F53484541ULL

typedef struct heap_block
{
    u64 size;
    u64 magic;

    struct heap_block *previous;
    struct heap_block *next;

    u32 free;
    u32 reserved;
} ALIGNED(16) heap_block_t;

#define HEAP_HEADER_SIZE ((u64)sizeof(heap_block_t))

static heap_block_t *heap_first = NULL;
static heap_block_t *heap_last = NULL;

static u64 heap_end = HEAP_BASE;
static u64 heap_page_count = 0;

static bool heap_initialized = false;


/* ============================================================
   Internal helpers
   ============================================================ */

static u64 heap_align(u64 size)
{
    return (size + HEAP_ALIGNMENT - 1) &
           ~(HEAP_ALIGNMENT - 1);
}


static bool heap_expand(void)
{
    if (!heap_initialized)
        return false;

    if (heap_page_count >=
        HEAP_MAX_SIZE / NETOS_PAGE_SIZE)
    {
        return false;
    }

    u64 physical = pmm_alloc_page();

    if (physical == 0)
        return false;

    if (!mmu_map_page(heap_end, physical))
    {
        pmm_free_page(physical);
        return false;
    }

    /*
     * Extend the final free block if possible.
     */

    if (heap_last != NULL && heap_last->free)
    {
        heap_last->size += NETOS_PAGE_SIZE;
    }
    else
    {
        heap_block_t *block =
            (heap_block_t *)(usize)heap_end;

        block->size = NETOS_PAGE_SIZE - HEAP_HEADER_SIZE;
        block->magic = HEAP_MAGIC;
        block->previous = heap_last;
        block->next = NULL;
        block->free = true;
        block->reserved = 0;

        if (heap_last != NULL)
            heap_last->next = block;
        else
            heap_first = block;

        heap_last = block;
    }

    heap_end += NETOS_PAGE_SIZE;
    heap_page_count++;

    return true;
}


static heap_block_t *heap_find_free(u64 size)
{
    heap_block_t *block = heap_first;

    while (block != NULL)
    {
        if (block->magic == HEAP_MAGIC &&
            block->free &&
            block->size >= size)
        {
            return block;
        }

        block = block->next;
    }

    return NULL;
}


static void heap_split(heap_block_t *block, u64 size)
{
    if (block->size < size + HEAP_HEADER_SIZE +
                      HEAP_ALIGNMENT)
    {
        return;
    }

    u8 *new_address =
        (u8 *)block + HEAP_HEADER_SIZE + size;

    heap_block_t *new_block =
        (heap_block_t *)new_address;

    new_block->size =
        block->size - size - HEAP_HEADER_SIZE;

    new_block->magic = HEAP_MAGIC;
    new_block->previous = block;
    new_block->next = block->next;
    new_block->free = true;
    new_block->reserved = 0;

    if (new_block->next != NULL)
        new_block->next->previous = new_block;
    else
        heap_last = new_block;

    block->next = new_block;
    block->size = size;
}


static heap_block_t *heap_validate_pointer(void *address)
{
    if (address == NULL)
        return NULL;

    u64 pointer = (u64)(usize)address;

    if (pointer < HEAP_BASE + HEAP_HEADER_SIZE ||
        pointer >= heap_end)
    {
        return NULL;
    }

    heap_block_t *block =
        (heap_block_t *)(usize)(pointer - HEAP_HEADER_SIZE);

    if (block->magic != HEAP_MAGIC)
        return NULL;

    if ((u64)(usize)(block + 1) != pointer)
        return NULL;

    if (block->size > heap_end - pointer)
        return NULL;

    return block;
}


/* ============================================================
   Initialize heap
   ============================================================ */

bool heap_init(void)
{
    if (heap_initialized || !mmu_is_enabled())
        return false;

    if (NETOS_PAGE_SIZE < HEAP_HEADER_SIZE +
                          HEAP_ALIGNMENT)
    {
        return false;
    }

    u64 physical = pmm_alloc_page();

    if (physical == 0)
        return false;

    if (!mmu_map_page(HEAP_BASE, physical))
    {
        pmm_free_page(physical);
        return false;
    }

    heap_block_t *initial =
        (heap_block_t *)(usize)HEAP_BASE;

    initial->size =
        NETOS_PAGE_SIZE - HEAP_HEADER_SIZE;

    initial->magic = HEAP_MAGIC;
    initial->previous = NULL;
    initial->next = NULL;
    initial->free = true;
    initial->reserved = 0;

    heap_first = initial;
    heap_last = initial;

    heap_end = HEAP_BASE + NETOS_PAGE_SIZE;
    heap_page_count = 1;

    heap_initialized = true;

    return true;
}


/* ============================================================
   Allocate memory
   ============================================================ */

void *kmalloc(usize requested_size)
{
    if (!heap_initialized)
        return NULL;

    u64 size = (u64)requested_size;

    if (size == 0)
        size = HEAP_ALIGNMENT;

    if (size > HEAP_MAX_SIZE - HEAP_HEADER_SIZE)
        return NULL;

    if (size > (~0ULL - HEAP_ALIGNMENT + 1))
        return NULL;

    size = heap_align(size);

    if (size > HEAP_MAX_SIZE - HEAP_HEADER_SIZE)
        return NULL;

    heap_block_t *block = heap_find_free(size);

    while (block == NULL)
    {
        if (!heap_expand())
            return NULL;

        block = heap_find_free(size);
    }

    heap_split(block, size);

    block->free = false;

    return (void *)(block + 1);
}


/* ============================================================
   Free memory
   ============================================================ */

bool kfree(void *address)
{
    if (address == NULL)
        return true;

    if (!heap_initialized)
        return false;

    heap_block_t *block =
        heap_validate_pointer(address);

    if (block == NULL || block->free)
        return false;

    block->free = true;

    /*
     * Merge with the next adjacent free block.
     */

    heap_block_t *next = block->next;

    if (next != NULL && next->free &&
        next->magic == HEAP_MAGIC)
    {
        block->size += HEAP_HEADER_SIZE + next->size;

        block->next = next->next;

        if (block->next != NULL)
            block->next->previous = block;
        else
            heap_last = block;

        next->magic = 0;
    }

    /*
     * Merge with the previous adjacent free block.
     */

    heap_block_t *previous = block->previous;

    if (previous != NULL && previous->free &&
        previous->magic == HEAP_MAGIC)
    {
        previous->size += HEAP_HEADER_SIZE + block->size;

        previous->next = block->next;

        if (previous->next != NULL)
            previous->next->previous = previous;
        else
            heap_last = previous;

        block->magic = 0;
    }

    return true;
}


/* ============================================================
   Allocate zero-initialized memory
   ============================================================ */

void *kcalloc(usize count, usize size)
{
    if (size != 0 && count > (~0ULL / size))
        return NULL;

    u64 total = (u64)count * (u64)size;

    void *address = kmalloc((usize)total);

    if (address == NULL)
        return NULL;

    u8 *bytes = (u8 *)address;

    for (u64 i = 0; i < total; i++)
        bytes[i] = 0;

    return address;
}


/* ============================================================
   Resize an allocation
   ============================================================ */

void *krealloc(void *address, usize new_size)
{
    if (address == NULL)
        return kmalloc(new_size);

    if (new_size == 0)
    {
        kfree(address);
        return NULL;
    }

    heap_block_t *block =
        heap_validate_pointer(address);

    if (block == NULL || block->free)
        return NULL;

    if ((u64)new_size <= block->size)
        return address;

    void *new_address = kmalloc(new_size);

    if (new_address == NULL)
        return NULL;

    u8 *source = (u8 *)address;
    u8 *destination = (u8 *)new_address;

    for (u64 i = 0; i < block->size; i++)
        destination[i] = source[i];

    kfree(address);

    return new_address;
}


/* ============================================================
   Heap statistics
   ============================================================ */

void heap_get_stats(heap_stats_t *stats)
{
    if (stats == NULL)
        return;

    stats->total_bytes =
        heap_page_count * NETOS_PAGE_SIZE;

    stats->used_bytes = 0;
    stats->free_bytes = 0;

    stats->allocated_blocks = 0;
    stats->free_blocks = 0;

    stats->mapped_pages = heap_page_count;

    heap_block_t *block = heap_first;

    while (block != NULL)
    {
        if (block->magic == HEAP_MAGIC)
        {
            if (block->free)
            {
                stats->free_bytes += block->size;
                stats->free_blocks++;
            }
            else
            {
                stats->used_bytes += block->size;
                stats->allocated_blocks++;
            }
        }

        block = block->next;
    }
}
