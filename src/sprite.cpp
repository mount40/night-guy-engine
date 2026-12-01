#include "sprite.h"
#include "night_guy.h"
#include "file/file.h"

void load_sprite(GameMemory* memory, const char* sprite_path, Sprite* sprite) {
  if (memory->trans_mem_size < MB(1)) {
    LOG(L_ERR, "Insufficient transient memory for loading assets.");
    return;
  }

  // Read the file into transient memory
  ui64 file_size = os_read_file(sprite_path, memory->trans_mem);
  if (file_size == 0) {
    LOG(L_ERR, "Failed to read sprite file: %s", sprite_path);
    return;
  }

  void* file_mem = memory->trans_mem;
  LOG(L_DBG, "File read into memory at %p, size: %llu", file_mem, file_size);

  // Update transient memory pointer and size
  memory->trans_mem = static_cast<ui8*>(memory->trans_mem) + file_size;
  memory->trans_mem_size -= file_size;

  // Parse BMP
  parse_bmp(memory, &sprite->pixel_data, file_mem, &sprite->width, &sprite->height);

  if (!sprite->pixel_data) {
    LOG(L_ERR, "Failed to parse BMP for sprite at %s", sprite_path);
    return;
  }
}
