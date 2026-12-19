#pragma once
// Palette, themes and animation helpers.
#include <imgui.h>
#include <imgui_internal.h>
#include <unordered_map>

namespace ui
{
// Only ImVec4 members: update_theme() animates them as an array.
struct palette
{
    ImVec4 bg_base;
    ImVec4 bg_panel;
    ImVec4 bg_card;
    ImVec4 bg_control;
    ImVec4 bg_hover;
    ImVec4 accent;
    ImVec4 text_main;
    ImVec4 text_muted;
    ImVec4 border;
    ImVec4 border_light;
    ImVec4 track;
    ImVec4 track_off;
    ImVec4 dot;
};

struct theme_settings
{
    bool light{};
    ImVec4 accent{16 / 255.f, 185 / 255.f, 129 / 255.f, 1.f};
    float card_alpha{0.72f};
};

// Animated palette used for drawing.
palette& colors();
// Theme state edited by the UI; colors() follows it smoothly.
theme_settings& settings();

struct fonts_t
{
    ImFont* regular{};
    ImFont* semibold{};
    ImFont* title{};
};

fonts_t& fonts();

void load_fonts();
// Call once per frame after ImGui::NewFrame(): animates colors() toward settings() and refreshes ImGui style.
void update_theme(bool instant = false);

[[nodiscard]] ImU32 packed(const ImVec4& color);
[[nodiscard]] ImVec4 mix(const ImVec4& from, const ImVec4& to, float amount);
[[nodiscard]] ImVec4 with_alpha(ImVec4 color, float alpha);
[[nodiscard]] float approach(float current, float target, float duration);
[[nodiscard]] float animate(ImGuiID id, bool enabled, float duration = 0.14f);
void spring_to(float& position, float& velocity, float target);

void soft_shadow(ImDrawList* draw, ImVec2 min, ImVec2 max, float rounding, ImVec2 offset, float spread,
                 ImVec4 tint, float strength);
void gradient_rect(ImDrawList* draw, ImVec2 min, ImVec2 max, ImU32 from, ImU32 to, float rounding,
                   bool horizontal = true);
void pointer_cursor_if_hovered();
}
