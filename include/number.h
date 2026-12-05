
#ifndef NETOS_NUMBER_H
#define NETOS_NUMBER_H

#include "types.h"

/*
 * Parse a signed or unsigned integer.
 *
 * Base:
 *   0       Automatically detect decimal, octal, or hexadecimal.
 *   2-36    Explicit number base.
 *
 * Returns false for invalid input or overflow.
 * consumed receives the number of characters consumed.
 */

bool parse_i64(
    const char *str,
    u32 base,
    i64 *result,
    usize *consumed
);

bool parse_u64(
    const char *str,
    u32 base,
    u64 *result,
    usize *consumed
);

/*
 * Convert integers into null-terminated strings.
 *
 * Supported bases: 2-36.
 * Returns false if the base is invalid or the buffer is too small.
 */

bool u64_to_string(
    u64 value,
    u32 base,
    bool uppercase,
    char *buffer,
    usize buffer_size
);

bool i64_to_string(
    i64 value,
    u32 base,
    bool uppercase,
    char *buffer,
    usize buffer_size
);

#endif
