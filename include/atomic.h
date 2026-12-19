
#ifndef NETOS_ATOMIC_H
#define NETOS_ATOMIC_H

#include "types.h"

/*
 * ============================================================
 * NetOS - Atomic Operations
 * ============================================================
 */

/* Atomic data types */

typedef struct
{
    volatile u32 value;
} atomic_u32_t;

typedef struct
{
    volatile u64 value;
} atomic_u64_t;

/* Static initialization */

#define ATOMIC_U32_INIT(initial) { (u32)(initial) }
#define ATOMIC_U64_INIT(initial) { (u64)(initial) }

/* ============================================================
 * 32-bit Atomic Operations
 * ============================================================
 */

static inline u32 atomic_load_u32(const atomic_u32_t *object)
{
    return __atomic_load_n(&object->value, __ATOMIC_ACQUIRE);
}

static inline void atomic_store_u32(
    atomic_u32_t *object,
    u32 value)
{
    __atomic_store_n(&object->value, value, __ATOMIC_RELEASE);
}

static inline u32 atomic_fetch_add_u32(
    atomic_u32_t *object,
    u32 value)
{
    return __atomic_fetch_add(
        &object->value,
        value,
        __ATOMIC_ACQ_REL
    );
}

static inline u32 atomic_exchange_u32(
    atomic_u32_t *object,
    u32 value)
{
    return __atomic_exchange_n(
        &object->value,
        value,
        __ATOMIC_ACQ_REL
    );
}

static inline bool atomic_compare_exchange_u32(
    atomic_u32_t *object,
    u32 *expected,
    u32 desired)
{
    return __atomic_compare_exchange_n(
        &object->value,
        expected,
        desired,
        false,
        __ATOMIC_ACQ_REL,
        __ATOMIC_ACQUIRE
    );
}

/* ============================================================
 * 64-bit Atomic Operations
 * ============================================================
 */

static inline u64 atomic_load_u64(const atomic_u64_t *object)
{
    return __atomic_load_n(&object->value, __ATOMIC_ACQUIRE);
}

static inline void atomic_store_u64(
    atomic_u64_t *object,
    u64 value)
{
    __atomic_store_n(&object->value, value, __ATOMIC_RELEASE);
}

static inline u64 atomic_fetch_add_u64(
    atomic_u64_t *object,
    u64 value)
{
    return __atomic_fetch_add(
        &object->value,
        value,
        __ATOMIC_ACQ_REL
    );
}

static inline u64 atomic_exchange_u64(
    atomic_u64_t *object,
    u64 value)
{
    return __atomic_exchange_n(
        &object->value,
        value,
        __ATOMIC_ACQ_REL
    );
}

static inline bool atomic_compare_exchange_u64(
    atomic_u64_t *object,
    u64 *expected,
    u64 desired)
{
    return __atomic_compare_exchange_n(
        &object->value,
        expected,
        desired,
        false,
        __ATOMIC_ACQ_REL,
        __ATOMIC_ACQUIRE
    );
}

#endif
