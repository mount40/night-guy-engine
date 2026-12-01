#pragma once
#include "sprite.h"

struct GameMemory;

void parse_bmp(GameMemory* memory, void** dst, void* src,
               ui32* out_width, ui32* out_height);

// Platform specific
ui64 os_read_file(const char* file_path, void* out);
