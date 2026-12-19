#include "theme.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>

namespace ui
{
namespace
{
constexpr ImVec4 rgb(int r, int g, int b, float a = 1.0f)
{
    return {r / 255.f, g / 255.f, b / 255.f, a};
}

constexpr palette k_dark{
    rgb(9, 11, 11),        rgb(16, 19, 19, 0.88f), rgb(22, 26, 26, 0.72f), rgb(28, 33, 33, 0.95f),
    {1, 1, 1, 0.06f},      {},                     rgb(236, 240, 238),     rgb(138, 150, 146),
    {1, 1, 1, 0.07f},      {1, 1, 1, 0.13f},       {1, 1, 1, 0.08f},       rgb(46, 52, 52, 0.95f),
    {1, 1, 1, 0.055f},
};

constexpr palette k_light{
    rgb(243, 245, 247),    rgb(255, 255, 255, 0.90f), rgb(255, 255, 255, 0.80f), rgb(238, 241, 244),
    {0, 0, 0, 0.05f},      {},                        rgb(17, 24, 39),           rgb(107, 114, 128),
    {0, 0, 0, 0.07f},      {0, 0, 0, 0.12f},          {0, 0, 0, 0.08f},          rgb(209, 213, 219),
    {0, 0, 0, 0.08f},
};

void apply_style()
{
    const auto& c = colors();
    auto* col = ImGui::GetStyle().Colors;
    col[ImGuiCol_Text] = c.text_main;
    col[ImGuiCol_TextDisabled] = c.text_muted;
    col[ImGuiCol_WindowBg] = c.bg_base;
    col[ImGuiCol_ChildBg] = {0, 0, 0, 0};
    col[ImGuiCol_PopupBg] = with_alpha(c.bg_panel, 0.98f);
    col[ImGuiCol_Border] = c.border;
    col[ImGuiCol_FrameBg] = c.bg_control;
    col[ImGuiCol_FrameBgHovered] = mix(c.bg_control, c.accent, 0.12f);
    col[ImGuiCol_FrameBgActive] = mix(c.bg_control, c.accent, 0.25f);
    col[ImGuiCol_ScrollbarBg] = {0, 0, 0, 0};
    col[ImGuiCol_ScrollbarGrab] = c.border_light;
    col[ImGuiCol_ScrollbarGrabHovered] = with_alpha(c.accent, 0.6f);
    col[ImGuiCol_ScrollbarGrabActive] = c.accent;
    col[ImGuiCol_CheckMark] = c.accent;
    col[ImGuiCol_SliderGrab] = c.accent;
    col[ImGuiCol_SliderGrabActive] = c.accent;
    col[ImGuiCol_Button] = c.bg_control;
    col[ImGuiCol_ButtonHovered] = mix(c.bg_control, c.accent, 0.35f);
    col[ImGuiCol_ButtonActive] = c.accent;
    col[ImGuiCol_Header] = with_alpha(c.accent, 0.35f);
    col[ImGuiCol_HeaderHovered] = with_alpha(c.accent, 0.55f);
    col[ImGuiCol_HeaderActive] = c.accent;
    col[ImGuiCol_TextSelectedBg] = with_alpha(c.accent, 0.40f);
    col[ImGuiCol_NavCursor] = c.accent;
}
}

palette& colors()
{
    static palette value = k_dark;
    return value;
}

theme_settings& settings()
{
    static theme_settings value{};
    return value;
}

fonts_t& fonts()
{
    static fonts_t value{};
    return value;
}

void load_fonts()
{
    auto& io = ImGui::GetIO();
    auto& f = fonts();
    const auto add = [&](const char* path, float size) -> ImFont*
    { return std::filesystem::exists(path) ? io.Fonts->AddFontFromFileTTF(path, size) : nullptr; };
    f.regular = add("C:\\Windows\\Fonts\\segoeui.ttf", 16.0f);
    f.semibold = add("C:\\Windows\\Fonts\\seguisb.ttf", 16.0f);
    f.title = add("C:\\Windows\\Fonts\\seguibl.ttf", 22.0f);
    if (!f.regular)
        f.regular = io.Fonts->AddFontDefault();
    if (!f.semibold)
        f.semibold = f.regular;
    if (!f.title)
        f.title = f.semibold;
    io.FontDefault = f.regular;

    auto& style = ImGui::GetStyle();
    style.WindowRounding = 18.0f;
    style.ChildRounding = 16.0f;
    style.FrameRounding = 10.0f;
    style.PopupRounding = 14.0f;
    style.GrabRounding = 10.0f;
    style.ScrollbarRounding = 10.0f;
    style.ScrollbarSize = 8.0f;
    style.WindowBorderSize = 1.0f;
    style.ChildBorderSize = 1.0f;
    style.PopupBorderSize = 1.0f;
    style.FrameBorderSize = 0.0f;
    style.WindowPadding = {0.0f, 0.0f};
    style.FramePadding = {12.0f, 7.0f};
    style.ItemSpacing = {10.0f, 8.0f};
}

void update_theme(bool instant)
{
    const auto& s = settings();
    auto target = s.light ? k_light : k_dark;
    target.accent = s.accent;
    target.bg_card.w = s.card_alpha * (s.light ? 1.1f : 1.0f);

    auto* current = reinterpret_cast<ImVec4*>(&colors());
    const auto* goal = reinterpret_cast<const ImVec4*>(&target);
    constexpr auto count = sizeof(palette) / sizeof(ImVec4);
    for (std::size_t i = 0; i < count; ++i)
    {
        const auto t = instant ? 1.0f : std::clamp(ImGui::GetIO().DeltaTime / 0.22f, 0.0f, 1.0f);
        current[i] = mix(current[i], goal[i], t);
    }
    apply_style();
}

ImU32 packed(const ImVec4& color)
{
    return ImGui::ColorConvertFloat4ToU32(color);
}

ImVec4 mix(const ImVec4& from, const ImVec4& to, float amount)
{
    return {from.x + (to.x - from.x) * amount, from.y + (to.y - from.y) * amount, from.z + (to.z - from.z) * amount,
            from.w + (to.w - from.w) * amount};
}

ImVec4 with_alpha(ImVec4 color, float alpha)
{
    color.w = alpha;
    return color;
}

float approach(float current, float target, float duration)
{
    const auto step = duration > 0.0f ? ImGui::GetIO().DeltaTime / duration : 1.0f;
    return current + (target - current) * std::clamp(step, 0.0f, 1.0f);
}

float animate(ImGuiID id, bool enabled, float duration)
{
    static std::unordered_map<ImGuiID, float> states;
    auto& value = states[id];
    value = approach(value, enabled ? 1.0f : 0.0f, duration);
    return value;
}

void spring_to(float& position, float& velocity, float target)
{
    const auto dt = std::min(ImGui::GetIO().DeltaTime, 1.0f / 30.0f);
    constexpr auto stiffness = 430.0f;
    constexpr auto damping = 24.0f;
    velocity += (target - position) * stiffness * dt;
    velocity *= std::exp(-damping * dt);
    position += velocity * dt;
    if (std::abs(target - position) < 0.0005f && std::abs(velocity) < 0.005f)
    {
        position = target;
        velocity = 0.0f;
    }
}

void soft_shadow(ImDrawList* draw, ImVec2 min, ImVec2 max, float rounding, ImVec2 offset, float spread,
                 ImVec4 tint, float strength)
{
    constexpr int layers = 18;
    for (int layer = layers; layer >= 1; --layer)
    {
        const auto outer = static_cast<float>(layer) / layers;
        const auto expansion = spread * outer;
        const auto falloff = 1.0f - outer;
        tint.w = strength * (0.012f + falloff * falloff * 0.075f);
        draw->AddRectFilled(min + offset - ImVec2{expansion, expansion}, max + offset + ImVec2{expansion, expansion},
                            packed(tint), rounding + expansion);
    }
}

void gradient_rect(ImDrawList* draw, ImVec2 min, ImVec2 max, ImU32 from, ImU32 to, float rounding, bool horizontal)
{
    draw->PathRect(min, max, rounding);
    const auto first = draw->VtxBuffer.Size;
    draw->PathFillConvex(IM_COL32_WHITE);
    const auto last = draw->VtxBuffer.Size;
    const auto span = std::max(1.0f, horizontal ? max.x - min.x : max.y - min.y);
    const auto channel = [](ImU32 value, int shift) { return static_cast<float>((value >> shift) & 0xff); };
    for (int i = first; i < last; ++i)
    {
        auto& v = draw->VtxBuffer[i];
        const auto t = std::clamp(((horizontal ? v.pos.x - min.x : v.pos.y - min.y)) / span, 0.0f, 1.0f);
        const auto coverage = channel(v.col, IM_COL32_A_SHIFT) / 255.0f;
        const auto lerp = [&](int shift)
        { return static_cast<int>(std::clamp(channel(from, shift) + (channel(to, shift) - channel(from, shift)) * t, 0.0f, 255.0f)); };
        v.col = IM_COL32(lerp(IM_COL32_R_SHIFT), lerp(IM_COL32_G_SHIFT), lerp(IM_COL32_B_SHIFT),
                         static_cast<int>(lerp(IM_COL32_A_SHIFT) * coverage));
    }
}

void pointer_cursor_if_hovered()
{
    if (ImGui::IsItemHovered())
        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
}
}
