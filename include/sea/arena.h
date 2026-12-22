// SPDX-License-Identifier: MIT
/**
 * @file arena.h
 * @brief Arena style allocators
 *
 * Arena or Linear allocator allows to sequentially allocate memory and free
 * all of it in a single call. So callers can make many allocations and just
 * one free. This structure is suited for when we expect linear growth of
 * memory and have a desired "end of lifetime".
 *
 * @par Example
 * @include arena.c
 */
#pragma once

#include "alloc.h"
#include <stddef.h>
#include <string.h>

/** @brief default size for an arena (1 MB) */
constexpr size_t SEA_DEFAULT_ARENA_SIZE = 1024 * 1024;

/** @brief Arena error codes */
typedef enum SArenaError {
    SArenaErrorSuccess = 1, /**< success/no error */
    SArenaErrorNoMem,       /**< memory allocation failed */
    SArenaErrorInvalid,     /**< invalid arguments */
} SArenaError;

/** @brief Static Arena */
typedef struct SArena {
    uint8_t *_data;
    size_t _len;
    size_t _prev_offset;
    size_t _curr_offset;
} SArena;

/** @brief initialize the arena with sz bytes using desired allocator.
 *
 *  @param[out] arena receives initialized arena
 *  @param[in] al call for memory allocation
 *  @param[in] sz size of arena buffer in bytes
 *
 *  @return error status code
 *  @retval SArenaErrorSuccess Success.
 *  @retval SArenaErrorNoMem allocation failed
 *  @retval SArenaErrorInvalid invalid arguments (arena or al.alloc is null, sz
 * is zero)
 * */
SArenaError sea_arena_init(SArena *arena, SAllocator al, size_t sz);

/** @brief initialize the arena with SEA_DEFAULT_ARENA_SIZE
 *
 *  @param[out] arena receives initialized arena
 *  @param[in] al call for memory allocation
 *
 *  @return error status code
 *  @retval SArenaErrorSuccess Success.
 *  @retval SArenaErrorNoMem allocation failed
 *  @retval SArenaErrorInvalid invalid arguments (arena or al.alloc is null
 * */
SArenaError sea_arena_default(SArena *arena, SAllocator al);

/** @brief initialize the arena with sz bytes using a backing buffer.
 *
 *  @param[out] arena receives initialized arena
 *  @param[in] buf backing buffer
 *  @param[in] sz size of buffer in bytes
 *
 *  @return error status code
 *  @retval SArenaErrorSuccess Success.
 *  @retval SArenaErrorInvalid invalid arguments
 *
 *  @pre @arena is not null
 * */
SArenaError sea_arena_with_buf(SArena *arena, void *buf, size_t sz);

/** @brief Uninitialize the arena
 *
 *  @param[in, out] arena to unitialize
 *  @param[in] al allocator to free memory (may be the same that allocated it)
 *
 *  @pos @arena is reset to default values. Underlying memory is free.
 *  @note does nothing under null values
 * */
void sea_arena_destroy(SArena *arena, SAllocator al);

/** @brief allocates with custom alignment
 *
 * @param[in] arena Arena to alloc into
 * @param[in] sz size of data
 * @param[in] align alignment of data
 *
 * @return pointer to new allocated memory
 * @retval nullptr allocation failed
 *
 * @pre arena is not null
 * @pre sz is greater than zero
 * @pre align is a power of two
 * */
void *sea_arena_aligned_alloc(SArena *arena, size_t sz, size_t align);

/** @brief allocates memory from the arena
 *
 * @param[in] arena Arena to alloc into
 * @param[in] sz size of data
 *
 * @return pointer to new allocated memory
 * @retval nullptr allocation failed
 *
 * @pre arena is not null
 * @pre sz is greater than zero
 * @note uses default alignment
 * */
void *sea_arena_alloc(SArena *arena, size_t sz);

/** @brief resizes data into a new size. It may reallocate or grow in place.
 *
 * @note on reallocation old memory is not freed

 * @param[in] arena Arena to resize into
 * @param[in] old_ptr pointer to current data
 * @param[in] old_sz size of current data
 * @param[in] new_sz new desired size for data
 * @param[in] align desired alignment
 *
 * @return pointer to new allocated memory
 * @retval nullptr allocation failed
 *
 * @pre arena is not null
 * @pre old_ptr must belong to @arena (or be null)
 * @pre new_sz is greater than zero
 * @pre align is a power of two
 *
 * @note if @old_ptr or @old_sz is zero, this behaves as
 @sea_arena_aligned_alloc
 * */
void *sea_arena_aligned_resize(SArena *arena, void *old_ptr, size_t old_sz,
                               size_t new_sz, size_t align);

/** @brief resizes data into a new size. It may reallocate or grow in place.
 *
 * @note on reallocation old memory is not freed

 * @param[in] arena Arena to resize into
 * @param[in] old_ptr pointer to current data
 * @param[in] old_sz size of current data
 * @param[in] new_sz new desired size for data
 *
 * @return pointer to new allocated memory
 * @retval nullptr allocation failed
 *
 * @pre arena is not null
 * @pre old_ptr must belong to @arena (or be null)
 * @pre new_sz is greater than zero
 *
 * @note if @old_ptr or @old_sz is zero, this behaves as @sea_arena_alloc
 * @note uses default alignment
 * */
void *sea_arena_resize(SArena *arena, void *old_ptr, size_t old_sz,
                       size_t new_sz);

/** @brief Mark the content of the arena as empty.
 *
 * @param[in, out] arena Arena to clear
 * */
void sea_arena_clear(SArena *arena);

/** @brief get the maximum size of the arena
 *
 * @param[in] arena Arena to check size
 * @return Size of the arena in bytes
 * @retval 0 arena is empty or null
 * */
size_t sea_arena_size(const SArena *arena);

/** @brief get current fill stage of the arena in bytes
 *
 * @param[in] arena Arena to check size
 * @return Bytes filled in the arena
 * @retval 0 arena is empty of null
 * */
size_t sea_arena_pos(const SArena *arena);

/** @brief Returns if the arena is empty
 *
 * @param[in] arena Arena to check
 * @return if arena stored bytes is zero
 * */
bool sea_arena_empty(const SArena *arena);

/** @brief Returns if the arena is full
 *
 * @param[in] arena Arena to check
 * @return if arena stored bytes is equal to its capacity
 * */
bool sea_arena_full(const SArena *arena);

/** @brief Returns the underlying arena as an allocator
 *
 *  Useful for data structures that requires @SAllocator.
 *  Free function in the interface does nothing.
 * @param[in] arena underlying arena
 * @return SAllocator vtable for arena
 * */
[[nodiscard]] static inline SAllocator sea_arena_allocator(SArena *arena);

/** @brief Temporary Arena allows to return to a savepoint */
typedef struct STempArena {
    SArena *arena;
    size_t _prev_offset;
    size_t _curr_offset;
} STempArena;

/** @brief Creates a Temporary Arena and a saves the state of the underlying
 * Arena
 *  @param[in] arena Arena to save point
 *  @return A new STempArena
 * */
[[nodiscard]] STempArena sea_temp_arena_begin(SArena *arena);

/** @brief Ends the Temporary Arena and restore the underlying arena back to its
 * original state
 *  @param[in] temp arena to restore
 * */
void sea_temp_arena_end(STempArena temp);

#ifdef SEA_ARENA_IMPL
#ifndef SEA_ARENA_IMPL_DONE
#define SEA_ARENA_IMPL_DONE

#include "assert.h"

SArenaError sea_arena_init(SArena *arena, SAllocator al, size_t sz) {
    if (arena == nullptr || sz == 0 || al.alloc == nullptr) {
        return SArenaErrorInvalid;
    }
    arena->_curr_offset = 0;
    arena->_prev_offset = 0;
    arena->_len = sz;

    arena->_data = al.alloc(al.ctx, sz, SEA_DEFAULT_ALIGNMENT);
    if (arena->_data == nullptr) {
        return SArenaErrorNoMem;
    }
    return SArenaErrorSuccess;
}

SArenaError sea_arena_default(SArena *arena, SAllocator al) {
    return sea_arena_init(arena, al, SEA_DEFAULT_ARENA_SIZE);
}

SArenaError sea_arena_with_buf(SArena *arena, void *buf, size_t sz) {
    if (arena == nullptr)
        return SArenaErrorInvalid;
    if (buf == nullptr && sz > 0) {
        return SArenaErrorInvalid;
    }
    arena->_prev_offset = 0;
    arena->_curr_offset = 0;
    arena->_len = sz;
    arena->_data = buf;
    return SArenaErrorSuccess;
}

// first clean arena, then tries to free it
void sea_arena_destroy(SArena *arena, SAllocator al) {
    if (arena == nullptr)
        return;
    sea_arena_clear(arena);
    if (al.free == nullptr)
        return;
    al.free(al.ctx, arena->_data, arena->_len);
    arena->_len = 0;
}

/** @brief check if value is power of two */
[[nodiscard]] static inline bool sea__is_power_of_two(uintptr_t x) {
    return (x & (x - 1)) == 0;
}

/** @brief align a pointer forward into desired alignment */
[[nodiscard]] static inline uintptr_t sea__align_forward(uintptr_t ptr,
                                                         size_t align) {
    assert(sea__is_power_of_two(align) &&
           "Expected align to be a power of two");
    // modulo arithmetic to find the next multiple value of align and fit the
    // pointer in it.
    uintptr_t modulo = ptr % align;
    if (modulo != 0) {
        // if ptr not aligned push it to the next aligned value
        ptr += align - modulo;
    }
    return ptr;
}

void *sea_arena_aligned_alloc(SArena *arena, size_t sz, size_t align) {
    // Calculate new aligned position for data
    uintptr_t curr_ptr =
        (uintptr_t)arena->_data + (uintptr_t)arena->_curr_offset;
    uintptr_t new_offset = sea__align_forward(curr_ptr, align);
    new_offset -= (uintptr_t)arena->_data; // change to a relative offset

    // See if data has space in it
    if (new_offset <= arena->_len && sz <= arena->_len - new_offset) {
        // update prev and curr positions
        void *ptr = &arena->_data[new_offset];
        arena->_prev_offset = new_offset;
        arena->_curr_offset = new_offset + sz;

        // Zeros the memory
        memset(ptr, 0, sz);
        return ptr;
    }
    // Arena is out of memory
    return nullptr;
}

void *sea_arena_alloc(SArena *arena, size_t sz) {
    return sea_arena_aligned_alloc(arena, sz, SEA_DEFAULT_ALIGNMENT);
}

void *sea_arena_aligned_resize(SArena *arena, void *old_ptr, size_t old_sz,
                               size_t new_sz, size_t align) {
    assert(sea__is_power_of_two(align) &&
           "Expected align to be a power of two");

    uint8_t *old_mem = old_ptr;
    // no old values, just allocate
    if (old_mem == nullptr || old_sz == 0) {
        return sea_arena_aligned_alloc(arena, new_sz, align);
    }

    // check if is out bounds
    if (old_mem < arena->_data || old_mem >= arena->_data + arena->_len) {
        assert(0 && "old_ptr doesn't belong to this arena");
        return nullptr;
    }

    // can grow in place
    if (arena->_data + arena->_prev_offset == old_mem) {
        if (new_sz > arena->_len - arena->_curr_offset) {
            // Arena is out of memory
            return nullptr;
        }
        // update offset
        arena->_curr_offset = arena->_prev_offset + new_sz;
        // zero the extra space
        if (new_sz > old_sz) {
            memset(&old_mem[old_sz], 0, new_sz - old_sz);
        }
        return old_mem;
    } else {
        void *new_mem = sea_arena_aligned_alloc(arena, new_sz, align);
        if (new_mem == nullptr) {
            return nullptr;
        }
        // copy from old to new
        size_t copy_sz = old_sz < new_sz ? old_sz : new_sz;
        memmove(new_mem, old_mem, copy_sz);
        return new_mem;
    }
}

void *sea_arena_resize(SArena *arena, void *old_ptr, size_t old_sz,
                       size_t new_sz) {
    return sea_arena_aligned_resize(arena, old_ptr, old_sz, new_sz,
                                    SEA_DEFAULT_ALIGNMENT);
}

void sea_arena_clear(SArena *arena) {
    if (arena == nullptr)
        return;
    arena->_curr_offset = 0;
    arena->_prev_offset = 0;
}

size_t sea_arena_size(const SArena *arena) {
    if (arena == nullptr)
        return 0;
    return arena->_len;
}

size_t sea_arena_pos(const SArena *arena) {
    if (arena == nullptr)
        return 0;
    return arena->_curr_offset;
}

bool sea_arena_empty(const SArena *arena) {
    if (arena == nullptr)
        return true;
    return arena->_curr_offset == 0;
}

bool sea_arena_full(const SArena *arena) {
    if (arena == nullptr)
        return false;
    return arena->_curr_offset == arena->_len;
}

static inline void sea__arena_free(void *arena, void *ptr, size_t sz) {
    return;
}

static inline void *sea__arena_alloc(void *ctx, size_t sz, size_t align) {
    SArena *arena = ctx;
    return sea_arena_aligned_alloc(arena, sz, align);
}
static inline void *sea__arena_resize(void *ctx, void *old_ptr, size_t old_sz,
                                      size_t new_sz, size_t align) {
    SArena *arena = ctx;
    return sea_arena_aligned_resize(arena, old_ptr, old_sz, new_sz, align);
}

[[nodiscard]] static inline SAllocator sea_arena_allocator(SArena *arena) {
    return (SAllocator){
        .alloc = &sea__arena_alloc,
        .realloc = &sea__arena_resize,
        .free = &sea__arena_free,
        .ctx = arena,
    };
}

[[nodiscard]] STempArena sea_temp_arena_begin(SArena *arena) {
    return (STempArena){
        .arena = arena,
        ._curr_offset = arena->_curr_offset,
        ._prev_offset = arena->_prev_offset,
    };
}

void sea_temp_arena_end(STempArena temp) {
    temp.arena->_curr_offset = temp._curr_offset;
    temp.arena->_prev_offset = temp._prev_offset;
}

#endif
#endif
