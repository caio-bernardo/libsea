// SPDX-License-Identifier: MIT
/**
 * @file pool.h
 * @brief Pool style allocator
 *
 * A pool splits a backing buffer into chunks of memory of equal size, keeping
 * track of which are been used and which are available. Useful for when you
 * need allocate chunks of the same size and are created and destroyed
 * dynamically, specially if the types have the same lifetime.
 *
 * @par Example
 * @include pool.c
 **/

#pragma once

#include "alloc.h"
#include <cstring>
#include <stddef.h>
#include <stdint.h>

typedef enum SPoolError {
    SPoolErrorSuccess = 1,
    SPoolErrorNoMem,
    SPoolErrorInvalid,
} SPoolError;

typedef struct _SPoolFreeNode _SPoolFreeNode;

/** @brief  */
typedef struct SPool {
    uint8_t *_buf;
    size_t _len;
    size_t _chunk_size;

    _SPoolFreeNode *_head;
} SPool;

/** @brief initialize the pool using a desired allocator, with @len chunks of
 * size @chunk_sz
 *
 * param[out] pool pool to initialize
 * param[in] al allocator interface to get backing buffer
 * param[in] len desired number of chunks in the pool
 * param[in] chunk_sz size of each chunk in the pool
 * param[in] chunk_align alignment of each chunk in the pool
 *
 * @return resulting status code
 * @retval SPoolErrorSuccess no error
 * @retval SPoolErrorNoMem no memory available at @al
 * @retval SPoolErrorInvalid wrong arguments
 *
 * @pre @chunk_align is a power of two
 * @pre @chunk_sz is larger than uintptr_t
 * @pre @nmemb * @chunk_sz doens't overflow
 * */
[[nodiscard]] SPoolError sea_pool_init(SPool *pool, SAllocator al, size_t nmemb,
                                       size_t chunk_sz, size_t chunk_align);

/** @brief initialize the pool using a pre-allocated buffer
 *
 * @note caller is responsible to free this buffer

 * param[out] pool pool to initialize
 * param[in] al allocator interface to get backing buffer
 * param[in] len desired number of chunks in the pool
 * param[in] chunk_sz size of each chunk in the pool
 * param[in] chunk_align alignment of each chunk in the pool
 *
 * @return resulting status code
 * @retval SPoolErrorSuccess no error
 * @retval SPoolErrorNoMem no memory available at @al
 * @retval SPoolErrorInvalid wrong arguments
 *
 * @pre @chunk_align is a power of two
 * @pre @chunk_sz is larger than uintptr_t
 * @pre @nmemb * @chunk_sz doens't overflow
 * */
[[nodiscard]] SPoolError sea_pool_with_buffer(SPool *pool, void *buf, size_t sz,
                                              size_t chunk_sz,
                                              size_t chunk_align);

/** @brief Uninitialize the pool
 *
 * @param[in, out] pool Pool to destroy
 * @param[in] al allocator to call free
 *
 * @pos pool is reset to an default, uninitialize state
 * */
void sea_pool_destroy(SPool *pool, SAllocator al);

/** @brief Allocates an available chunk of memory in the pool, if any available
 *
 * @param[in] pool Pool to get chunk
 *
 * @return Free chunk of memory
 * @retval nullptr if @pool is nullptr or @pool is out of memory
 * */
void *sea_pool_alloc(SPool *pool);

/** @brief Free a pointer from the pool
 *
 * @param[in] pool Pool to free ptr from
 * @param[in] ptr pointer to chunk in the Pool
 */
void sea_pool_free(SPool *pool, void *ptr);

/** @brief Free all chunks in the pool.
 *
 * Operation is proportional to the number of chunks in the pool
 * */
void sea_pool_free_all(SPool *pool);

/** @brief Get number of members in the pool */
inline size_t sea_pool_size(const SPool *pool);

/** @brief Get number of free members in the pool */
inline size_t sea_pool_avail_memb(const SPool *pool);

/** @brief Get the number of in use members in the pool */
inline size_t sea_pool_inuse_memb(const SPool *pool);

/** @brief Returns the underlying pool as an allocator
 *
 *  Useful for data structures that requires @SAllocator.
 *  Free function in the interface does nothing.
 * @param[in] pool underlying pool
 * @return SAllocator vtable for pool
 * */
[[nodiscard]] static inline SAllocator sea_pool_allocator(SPool *pool);

#ifdef SEA_POOL_IMPL
#ifndef SEA_POOL_IMPL_DONE
#define SEA_POOL_IMPL_DONE

#include <assert.h>

struct _SPoolFreeNode {
    _SPoolFreeNode *next;
};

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

[[nodiscard]] SPoolError sea_pool_init(SPool *pool, SAllocator al, size_t nmemb,
                                       size_t chunk_sz, size_t chunk_align) {
    if (pool == nullptr) {
        return SPoolErrorInvalid;
    }
    // chunk_sz must fit at a _SPoolFreeNode inside it
    assert(chunk_sz >= sizeof(_SPoolFreeNode) && "chunk size is too small");

    size_t buffer_size = nmemb * chunk_sz;
    if (al.alloc == nullptr) {
        return SPoolErrorInvalid;
    }
    uint8_t *buffer = (uint8_t *)al.alloc(al.ctx, buffer_size, chunk_align);
    if (buffer == nullptr) {
        return SPoolErrorNoMem;
    }

    assert(buffer_size / chunk_sz >= nmemb &&
           "backing buffer is too small to fit nmemb");

    pool->_buf = buffer;
    pool->_len = buffer_size;
    pool->_chunk_size = chunk_sz;
    pool->_head = nullptr;

    sea_pool_free_all(pool);
    return SPoolErrorSuccess;
}

static inline uintptr_t sea__pool_align_forward(uintptr_t ptr, size_t align) {
    uintptr_t modulo;

    assert((align & (align - 1)) == 0);

    // Same as (p % a) but faster as 'a' is a power of two
    modulo = ptr & (align - 1);

    if (modulo != 0) {
        // If 'p' address is not aligned, push the address to the
        // next value which is aligned
        ptr += align - modulo;
    }
    return ptr ;
}

[[nodiscard]] SPoolError sea_pool_with_buffer(SPool *pool, void *buf,
                                              size_t buf_sz, size_t chunk_sz,
                                              size_t chunk_align) {
    if (pool == nullptr) {
        return SPoolErrorInvalid;
    }

    uintptr_t initial_start = (uintptr_t)buf;
    uintptr_t start =
        sea__pool_align_forward(initial_start, (uintptr_t)chunk_align);
    assert(buf_sz >= (size_t)(start - initial_start) &&
           "Backing buffer is too small to align");
    buf_sz -= (size_t)(start - initial_start);

    // Align chunk size up to the required chunk_alignment
    chunk_sz = sea__pool_align_forward(chunk_sz, chunk_align);

    // Assert that the parameters passed are valid
    assert(chunk_sz >= sizeof(_SPoolFreeNode) && "Chunk size is too small");
    assert(buf_sz >= chunk_sz &&
           "Backing buffer length is smaller than the chunk size");

    pool->_buf = (uint8_t *)buf;
    pool->_len = buf_sz;
    pool->_chunk_size = chunk_sz;
    pool->_head = nullptr;

    sea_pool_free_all(pool);
    return SPoolErrorSuccess;
}

void sea_pool_destroy(SPool *pool, SAllocator al) {
    if (pool == nullptr) {
        return;
    }
    al.free(al.ctx, pool->_buf, pool->_len);
    *pool = {0};
}

// Uses the space in the list to store data in the chunk
void *sea_pool_alloc(SPool *pool) {
    if (pool == nullptr) {
        return nullptr;
    }
    // lastest free node
    _SPoolFreeNode *node = pool->_head;

    if (node == nullptr) {
        return nullptr;
    }

    pool->_head = node->next;
    return memset(node, 0, pool->_chunk_size);
}

// Pool uses the chunk space to store the node for the free list
void sea_pool_free(SPool *pool, void *ptr) {
    if (pool == nullptr || ptr == nullptr) {
        return;
    }
    uintptr_t start = (uintptr_t)pool->_buf;
    uintptr_t end = (uintptr_t)&pool->_buf[pool->_len];
    if (!(start <= (uintptr_t)ptr && (uintptr_t)ptr < end)) {
        assert(0 && "ptr does not belong in pool memory space");
        return;
    }

    _SPoolFreeNode *node = (_SPoolFreeNode *)ptr;
    node->next = pool->_head;
    pool->_head = node;
}

void sea_pool_free_all(SPool *pool) {
    size_t nmemb = pool->_len / pool->_chunk_size;

    pool->_head = nullptr;
    for (size_t i = 0; i < nmemb; i++) {
        _SPoolFreeNode *node =
            (_SPoolFreeNode *)&pool->_buf[i * pool->_chunk_size];
        node->next = pool->_head;
        pool->_head = node;
    }
}

static inline void *sea__pool_allocator_alloc(void *ctx, size_t sz,
                                              size_t align) {
    SPool *pool = (SPool *)ctx;
    return sea_pool_alloc(pool);
}

static inline void *sea__pool_allocator_resize(void *ctx, void *old_ptr,
                                               size_t old_sz, size_t new_sz,
                                               size_t align) {
    return nullptr;
}

static inline void sea__pool_allocator_free(void *ctx, void *ptr, size_t sz) {
    SPool *pool = (SPool *)ctx;
    return sea_pool_free(pool, ptr);
}

[[nodiscard]] static inline SAllocator sea_pool_allocator(SPool *pool) {
    return (SAllocator){
        .alloc = &sea__pool_allocator_alloc,
        .realloc = &sea__pool_allocator_resize,
        .free = &sea__pool_allocator_free,
        .ctx = pool,
    };
}

inline size_t sea_pool_size(const SPool *pool) {
    return pool->_len / pool->_chunk_size;
}

inline size_t sea_pool_avail_memb(const SPool *pool) {
    // count free nodes in the list
    size_t count = 0;
    for (_SPoolFreeNode *curr = pool->_head; curr != nullptr;
         curr = curr->next) {
        count++;
    }
    return count;
}

inline size_t sea_pool_inuse_memb(const SPool *pool) {
    return sea_pool_size(pool) - sea_pool_avail_memb(pool);
}
#endif // SEA_POOL_IMPL_DONE
#endif // SEA_POOL_IMPL
