#include "memory.h"

MemoryArena CreateTransientArena(GameMemory* mem, ui32 arena_size) {
  MemoryArena arena = { mem->trans_mem, arena_size };
  mem->trans_mem = (void*)((ui8*)mem->trans_mem + arena_size);
  mem->trans_mem_size -= arena_size;
  return arena;
}
