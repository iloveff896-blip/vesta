#pragma once
#include <imgui.h>

namespace app
{
struct window_actions
{
    bool close{};
    bool minimize{};
};

// Height of the draggable title strip at the top of the window, in pixels.
inline constexpr float k_drag_height = 72.0f;

window_actions draw(ImVec2 display_size);
}
