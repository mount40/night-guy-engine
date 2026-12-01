#pragma once
#include "types.h"
#include "logging.hpp"
#include "defines.h"
#include "memory.h"

struct Color {
    r32 bgra[4];
    i16 bytes_per_pixel;
};

struct OffscreenBuffer {
    void *mem;
    i32 width;
    i32 height;
    i16 bytes_per_pixel = 4;
    i16 pitch;
};

// Called from the platform layer
void game_update_render(GameMemory* memory,
                        OffscreenBuffer* buffer,
                        r64 delta_time);

void resize_offscreen_buffer(OffscreenBuffer* buffer);

static void clear_offscreen_buffer(OffscreenBuffer* buffer);
static void render_rectangle(OffscreenBuffer* buffer, r32 float_min_x,
                             r32 float_min_y,  r32 float_max_x,
                             r32 float_max_y);

static void render(OffscreenBuffer* buffer, i32 blue_offset, i32 green_offset);
