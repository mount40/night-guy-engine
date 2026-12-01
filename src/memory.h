#pragma once
#include "types.h"

struct GameMemory {
    bool is_init;
    ui64 persist_mem_size;
    void* persist_mem;
    ui64 trans_mem_size;
    void* trans_mem;
};

struct MemoryArena {
  void* mem;
  ui64 size;
};

MemoryArena CreateTransientArena(GameMemory* mem, ui32 arena_size);
// TODO(Vassilen): Finish this pls
/* static void PushStruct(const MemoryArena& arena, ui32 size); */
