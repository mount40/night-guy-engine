#pragma once
#include "types.h"
#include "math/math.h"

struct GameMemory;

struct Sprite {
  ui32 text_handle;
  ui32 width;
  ui32 height;
  vec2 pos;
  vec2 scale;
  r32 rot_angle;
  void* pixel_data;
};

void load_sprite(GameMemory* memory, const char* sprite_path, Sprite* sprite);
