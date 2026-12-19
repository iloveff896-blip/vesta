#pragma once
// Palette and animation helpers. Visual style derived from Vesta (Apache-2.0).
#include <imgui.h>
#include <imgui_internal.h>
#include <unordered_map>

namespace ui
{
struct palette
{
    ImVec4 bg_base{13 / 255.f, 13 / 255.f, 18 / 255.f, 0.96f};
    ImVec4 bg_panel{20 / 255.f, 20 / 255.f, 26 / 255.f, 0.90f};
    ImVec4 bg_card{28 / 255.f, 28 / 255.f, 36 / 255.f, 0.75f};
    ImVec4 bg_control{27 / 255.f, 27 / 255.f, 35 / 255.f, 0.94f};
    ImVec4 bg_hover{1.f, 1.f, 1.f, 0.08f};
    ImVec4 accent{124 / 255.f, 58 / 255.f, 237 / 255.f, 1.f};
    ImVec4 text_main{248 / 255.f, 248 / 255.f, 242 / 255.f, 1.f};
    ImVec4 text_muted{161 / 255.f, 161 / 255.f, 170 / 255.f, 1.f};
    ImVec4 border{1.f, 1.f, 1.f, 0.06f};
    ImVec4 border_light{1.f, 1.f, 1.f, 0.12f};
};

palette& colors();

struct fonts_t
{
    ImFont* regular{};
    ImFont* semibold{};
    ImFont* title{};
};

fonts_t& fonts();

void load_fonts();
void apply_style();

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
