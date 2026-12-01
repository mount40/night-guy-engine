#include "file.h"
#include "types.h"
#include "logging.hpp"
#include "night_guy.h"

void parse_bmp(GameMemory* memory, void** dst, void* src,
               ui32* out_width, ui32* out_height) {
  if (!memory || !memory->is_init || !src) {
    LOG(L_ERR, "Game memory not initialized or source is nullptr");      
    return;
  }

  // Read BMP file header and check validity.
  ui8* bmp_data = (ui8*)src;
  ui16 bmp_magic = *(ui16*)bmp_data;
  if (bmp_magic != 0x4D42) { // 'BM' in little-endian
    LOG(L_ERR, "Invalid BMP magic number. Expected 'BM'.");
    return;
  }

  i32 width = *(i32*)(bmp_data + 18);
  i32 height = *(i32*)(bmp_data + 22);
  ui16 bits_per_pixel = *(ui16*)(bmp_data + 28);

  if (bits_per_pixel != 32) {
    LOG(L_ERR, "BMP is not 32-bit. Found %d-bit BMP.", bits_per_pixel);
    return;
  }

  ui32 pixel_data_offset = *(ui32*)(bmp_data + 10);
  ui32 row_stride = width * 4; // 32-bit BMP, each pixel is 4 bytes

  ui64 sprite_size = sizeof(Sprite) + (width * height * 4);
  if (sprite_size > memory->persist_mem_size) {
    LOG(L_ERR, "Not enough persistent memory to load BMP.");
    return;
  }

  *dst = memory->persist_mem;
  memory->persist_mem = (ui8*)memory->persist_mem + sprite_size;
  memory->persist_mem_size -= sprite_size;  

  // Copy the pixel data from the BMP to the allocated memory.
  ui8* bmp_pixel_data = bmp_data + pixel_data_offset;
  ui8* sprite_pixel_data = (ui8*)(*dst);

  for (i32 y = 0; y < height; ++y) {
    i32 src_row = height - 1 - y; // BMP rows are stored bottom-to-top.
    ui32* src = (ui32*)(bmp_pixel_data + src_row * row_stride);
    ui32* dest = (ui32*)(sprite_pixel_data + y * width * 4);

    for (i32 x = 0; x < width; ++x) {
      // Read and swap the red and blue channels
      dest[x] = (src[x] & 0xFF00FF00) | ((src[x] & 0x00FF0000) >> 16) |
        ((src[x] & 0x000000FF) << 16);
    }
  }
  
  *out_width = width;
  *out_height = height;

  LOG(L_DBG, "Parsed BMP with dimensions %dx%d", width, height);
}
