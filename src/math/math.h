#pragma once

#include "../types.h"
#include "../defines.h"

static constexpr r32 radian = static_cast<r32>(M_PI) / 180.0f;

// Math utility functions
inline i32 convert_r32_to_i32(r32 A)
{
    return (i32)(A + 0.5f);
}

inline r32 to_rad(r32 deg) {
    return deg * radian;
}

#include "vec2.h"
#include "vec3.h"
#include "vec4.h"
#include "mat44.h"

