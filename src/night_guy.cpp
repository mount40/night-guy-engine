#include "night_guy.h"
#include "math/math.h"
#include "renderer/renderer.h"

void game_update_render(GameMemory* memory, OffscreenBuffer* buffer, r64 delta_time) {
  render(delta_time);
}
