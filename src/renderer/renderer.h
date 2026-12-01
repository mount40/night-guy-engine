#pragma once
#include "types.h"
#include "math/math.h"
#include "memory.h"

bool renderer_init(void* window_handle, ui32 width, ui32 height);
void renderer_shutdown();
void render(r64 delta_time);
