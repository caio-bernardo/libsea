// SPDX-License-Identifier: MIT
/**
 * @file alloc.h
 * @brief memory allocator interface
 *
 * Provides a small interface to allocate, free and resize memory. This allows
 * caller to define where and how data structures of libsea use memory.
 *
 * @note This module doesn't need to be implemented
 * */

#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/** @brief default alignment value */
constexpr size_t SEA_DEFAULT_ALIGNMENT = 2 * sizeof(intmax_t);

/** @brief Memory allocator interface */
typedef struct SAllocator {
    void *(*alloc)(
        void *ctx, size_t sz,
        size_t align); /**< allocate new memory with size + alignment */
    void *(*realloc)(void *ctx, void *old_ptr, size_t old_sz, size_t new_sz,
                     size_t align);                /**< resize old memory */
    void (*free)(void *ctx, void *ptr, size_t sz); /**< free allocated memory */
    void *ctx;                                     /**< context of caller */
} SAllocator;

static inline void sea__default_free(void *ctx, void *ptr, size_t sz) {
    free(ptr);
}

static inline void *sea__default_alloc(void *ctx, size_t sz, size_t align) {
    return aligned_alloc(align, sz);
}

// gcc doens't implement a aligned_realloc, so manual reallocation is needed
static void *sea__default_realloc(void *ctx, void *old_ptr, size_t old_sz,
                                  size_t new_sz, size_t align) {
    if (align <= alignof(max_align_t))
        return realloc(old_ptr, new_sz);

    if (new_sz > SIZE_MAX - (align - 1))
        return nullptr;
    size_t rounded = (new_sz + align - 1) & ~(align - 1);

    void *p = aligned_alloc(align, rounded);
    if (!p)
        return nullptr;

    if (old_ptr) {
        memcpy(p, old_ptr, old_sz < new_sz ? old_sz : new_sz);
        free(old_ptr);
    }
    return p;
}

/** @brief Default Heap allocator
 *
 * Uses stdlib.h functions to manage memory. Caller MUST free memory
 * @return vtable for heap allocator
 * @retval empty ctx with functions to heap allocate memory
 * */
[[nodiscard]] static inline SAllocator sea_default_allocator() {
    return (SAllocator){
        .alloc = &sea__default_alloc,
        .realloc = &sea__default_realloc,
        .free = &sea__default_free,
        .ctx = nullptr,
    };
}
