#ifndef NETOS_HEAP_H
#define NETOS_HEAP_H

#include "../include/types.h"

typedef struct
{
    u64 total_bytes;
    u64 used_bytes;
    u64 free_bytes;
    u64 mapped_pages;
    u64 allocated_blocks;
    u64 free_blocks;
} heap_stats_t;

bool heap_init(void);

void *kmalloc(usize size);
bool kfree(void *address);
void *kcalloc(usize count, usize size);
void *krealloc(void *address, usize new_size);

void heap_get_stats(heap_stats_t *stats);

#endif
