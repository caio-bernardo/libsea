#include "../../include/sea/alloc.h"
#define SEA_ARENA_IMPL
#include "../../include/sea/arena.h"


void allocates(SAllocator al) {
    assert(al.alloc(al.ctx, 16, SEA_DEFAULT_ALIGNMENT) != nullptr);
}

int main(void) {

    SArena arena = {0};
    SArenaError err = sea_arena_init(&arena, sea_default_allocator(), 1024);
    if (err != SArenaErrorSuccess) {
        return 1;
    }

    for (uint32_t i = 0; i < 64; i++) {
        allocates(sea_arena_allocator(&arena));
    }
    // arena is full
    assert(sea_arena_full(&arena));

    sea_arena_destroy(&arena, sea_default_allocator());
    return 0;
}
