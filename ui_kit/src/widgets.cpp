#include "widgets.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <type_traits>

namespace ui
{
namespace
{
constexpr float k_row_height = 42.0f;

struct card_state
{
    float height{};
};
std::unordered_map<ImGuiID, card_state> g_cards;
ImGuiID g_current_card{};
float g_card_start_y{};

struct spring
{
    float position{};
    float velocity{};
};
std::unordered_map<ImGuiID, spring> g_springs;
std::unordered_map<ImGuiID, float> g_slider_fill;

void begin_row(const char* label, float control_width, float control_height = 24.0f)
{
    ImGui::PushID(label);
    const auto start = ImGui::GetCursorScreenPos();
    const auto width = ImGui::GetContentRegionAvail().x;
    auto* draw = ImGui::GetWindowDrawList();
    const auto text_y = start.y + (k_row_height - ImGui::GetTextLineHeight()) * 0.5f;
    draw->AddText({start.x, text_y}, packed(colors().text_main), label, ImGui::FindRenderedTextEnd(label));
    ImGui::SetCursorScreenPos({start.x + width - control_width, start.y + (k_row_height - control_height) * 0.5f});
}

void end_row(ImVec2 row_start)
{
    ImGui::SetCursorScreenPos(row_start);
    ImGui::Dummy({ImGui::GetContentRegionAvail().x, k_row_height});
    ImGui::PopID();
}

void draw_nav_icon(ImDrawList* draw, int icon, ImVec2 c, ImU32 color)
{
    switch (icon)
    {
        case 0: // home
            draw->PathLineTo({c.x - 7, c.y - 1});
            draw->PathLineTo({c.x, c.y - 7});
            draw->PathLineTo({c.x + 7, c.y - 1});
            draw->PathStroke(color, 0, 1.7f);
            draw->AddRect({c.x - 5, c.y - 2}, {c.x + 5, c.y + 7}, color, 1.5f, 0, 1.7f);
            break;
        case 1: // sliders
            for (int i = 0; i < 3; ++i)
            {
                const auto y = c.y - 6 + i * 6.0f;
                draw->AddLine({c.x - 7, y}, {c.x + 7, y}, color, 1.6f);
                draw->AddCircleFilled({c.x - 4 + i * 4.0f, y}, 2.4f, color, 12);
            }
            break;
        case 2: // palette
            draw->AddCircle(c, 7.5f, color, 24, 1.7f);
            draw->AddCircleFilled({c.x - 3, c.y - 2}, 1.5f, color);
            draw->AddCircleFilled({c.x + 2, c.y - 3.5f}, 1.5f, color);
            draw->AddCircleFilled({c.x + 3.5f, c.y + 1.5f}, 1.5f, color);
            break;
        default: // info
            draw->AddCircle(c, 7.5f, color, 24, 1.7f);
            draw->AddLine({c.x, c.y - 0.5f}, {c.x, c.y + 4}, color, 1.8f);
            draw->AddCircleFilled({c.x, c.y - 3.5f}, 1.2f, color);
            break;
    }
}
}

bool nav_button(const char* label, bool active, int icon)
{
    const auto& c = colors();
    ImGui::InvisibleButton(label, {ImGui::GetContentRegionAvail().x, 46.0f});
    const auto clicked = ImGui::IsItemClicked();
    pointer_cursor_if_hovered();
    const auto id = ImGui::GetItemID();
    const auto hover_t = animate(id, ImGui::IsItemHovered());
    const auto active_t = animate(id + 1, active, 0.12f);
    const auto min = ImGui::GetItemRectMin();
    const auto max = ImGui::GetItemRectMax();
    auto* draw = ImGui::GetWindowDrawList();
    if (active_t > 0.01f)
        soft_shadow(draw, min, max, 14.0f, {0.0f, 5.0f}, 10.0f, with_alpha(c.accent, 1.0f), active_t * 0.70f);
    const auto idle = with_alpha(c.bg_hover, c.bg_hover.w * hover_t);
    draw->AddRectFilled(min, max, packed(mix(idle, c.accent, active_t)), 14.0f);
    const auto text = packed(mix(c.text_muted, {1, 1, 1, 1}, std::max(hover_t, active_t)));
    draw_nav_icon(draw, icon, {min.x + 26.0f, min.y + 23.0f}, text);
    draw->AddText({min.x + 48.0f, min.y + (46.0f - ImGui::GetTextLineHeight()) * 0.5f}, text, label,
                  ImGui::FindRenderedTextEnd(label));
    return clicked;
}

bool tab_button(const char* label, bool active)
{
    const auto& c = colors();
    const auto text_size = ImGui::CalcTextSize(label, nullptr, true);
    const auto size = ImVec2{text_size.x + 32.0f, text_size.y + 16.0f};
    ImGui::InvisibleButton(label, size);
    const auto clicked = ImGui::IsItemClicked();
    pointer_cursor_if_hovered();
    const auto id = ImGui::GetItemID();
    const auto hover_t = animate(id, ImGui::IsItemHovered());
    const auto active_t = animate(id + 1, active, 0.12f);
    const auto min = ImGui::GetItemRectMin();
    const auto max = ImGui::GetItemRectMax();
    auto* draw = ImGui::GetWindowDrawList();
    if (active_t > 0.01f)
        soft_shadow(draw, min, max, 20.0f, {0.0f, 4.0f}, 9.0f, with_alpha(c.accent, 1.0f), active_t * 0.55f);
    draw->AddRectFilled(min, max, packed(mix(mix(c.bg_card, c.bg_hover, hover_t), c.accent, active_t)), 20.0f);
    if (active_t < 0.99f)
        draw->AddRect(min, max, packed(mix(c.border, c.border_light, hover_t)), 20.0f);
    draw->AddText({min.x + 16.0f, min.y + 8.0f}, packed(mix(c.text_muted, {1, 1, 1, 1}, std::max(hover_t, active_t))),
                  label, ImGui::FindRenderedTextEnd(label));
    return clicked;
}

void section_title(const char* text)
{
    const auto& c = colors();
    ImGui::PushFont(fonts().semibold, 0.0f);
    const auto pos = ImGui::GetCursorScreenPos();
    auto* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled({pos.x, pos.y + 3.0f}, {pos.x + 3.0f, pos.y + ImGui::GetTextLineHeight() - 3.0f},
                        packed(c.accent), 2.0f);
    draw->AddText({pos.x + 11.0f, pos.y}, packed(c.text_main), text);
    const auto end_x = pos.x + ImGui::GetContentRegionAvail().x;
    const auto line_y = pos.y + ImGui::GetTextLineHeight() + 8.0f;
    draw->AddRectFilledMultiColor({pos.x, line_y}, {end_x, line_y + 1.0f}, packed(c.border_light),
                                  packed(with_alpha(c.border_light, 0.0f)), packed(with_alpha(c.border_light, 0.0f)),
                                  packed(c.border_light));
    ImGui::Dummy({0.0f, ImGui::GetTextLineHeight() + 10.0f});
    ImGui::PopFont();
}

void begin_card(const char* id, const char* title, float width)
{
    const auto& c = colors();
    const auto card_id = ImGui::GetID(id);
    auto& state = g_cards[card_id];
    g_current_card = card_id;

    ImGui::PushStyleColor(ImGuiCol_ChildBg, c.bg_card);
    ImGui::PushStyleColor(ImGuiCol_Border, c.border);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 14.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {20.0f, 16.0f});
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {10.0f, 0.0f});
    const auto height = state.height > 0.0f ? state.height : 200.0f;
    ImGui::BeginChild(id, {width, height}, ImGuiChildFlags_Borders,
                      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    g_card_start_y = ImGui::GetCursorPosY();
    section_title(title);
}

void end_card()
{
    auto& state = g_cards[g_current_card];
    const auto target = ImGui::GetCursorPosY() + 12.0f;
    state.height = state.height <= 0.0f ? target : approach(state.height, target, 0.25f);
    ImGui::EndChild();
    ImGui::PopStyleVar(4);
    ImGui::PopStyleColor(2);
}

bool toggle_row(const char* label, bool& value)
{
    const auto& c = colors();
    const auto row_start = ImGui::GetCursorScreenPos();
    constexpr auto size = ImVec2{46.0f, 24.0f};
    begin_row(label, size.x, size.y);
    bool changed = false;
    if (ImGui::InvisibleButton("##toggle", size))
    {
        value = !value;
        changed = true;
    }
    pointer_cursor_if_hovered();
    const auto id = ImGui::GetItemID();
    auto& s = g_springs[id];
    spring_to(s.position, s.velocity, value ? 1.0f : 0.0f);
    const auto hover = animate(id, ImGui::IsItemHovered(), 0.16f);
    const auto t = std::clamp(s.position, 0.0f, 1.0f);
    const auto min = ImGui::GetItemRectMin();
    const auto max = ImGui::GetItemRectMax();
    const auto center_y = (min.y + max.y) * 0.5f;

    auto* draw = ImGui::GetWindowDrawList();
    const auto off = mix(ImVec4{38 / 255.f, 38 / 255.f, 48 / 255.f, 0.88f}, ImVec4{50 / 255.f, 50 / 255.f, 62 / 255.f, 0.96f}, hover);
    if (t > 0.01f)
        soft_shadow(draw, min, max, 12.0f, {0.0f, 2.0f}, 6.0f, with_alpha(c.accent, 1.0f), t * 0.5f);
    draw->AddRectFilled(min, max, packed(mix(off, c.accent, t)), 12.0f);

    const auto knob = ImVec2{min.x + 12.0f + 22.0f * t, center_y};
    const auto stretch = std::min(std::abs(s.velocity) * 0.018f, 0.16f);
    const auto r = 9.0f + hover * 0.35f;
    draw->AddCircleFilled(knob + ImVec2{0.0f, 1.5f}, r + 1.0f, IM_COL32(0, 0, 0, 55), 28);
    draw->AddEllipseFilled(knob, {r * (1.0f + stretch), r * (1.0f - stretch * 0.45f)}, IM_COL32(250, 250, 252, 255), 0.0f, 28);
    end_row(row_start);
    return changed;
}

namespace
{
template<typename T>
bool slider_impl(const char* label, T& value, T min_v, T max_v, const char* text)
{
    const auto& c = colors();
    const auto row_start = ImGui::GetCursorScreenPos();
    constexpr auto width = 150.0f;
    constexpr auto height = 22.0f;
    const auto text_w = ImGui::CalcTextSize(text).x;
    begin_row(label, width + 12.0f + text_w, height);

    const auto value_pos = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddText({value_pos.x, value_pos.y + (height - ImGui::GetTextLineHeight()) * 0.5f},
                                        packed(c.text_muted), text);
    ImGui::SetCursorScreenPos({value_pos.x + text_w + 12.0f, value_pos.y});
    ImGui::InvisibleButton("##slider", {width, height});
    pointer_cursor_if_hovered();
    const auto id = ImGui::GetItemID();
    const auto active = ImGui::IsItemActive();
    const auto min = ImGui::GetItemRectMin();
    const auto max = ImGui::GetItemRectMax();

    bool changed = false;
    if (active)
    {
        const auto t = std::clamp((ImGui::GetIO().MousePos.x - min.x - 8.0f) / (width - 16.0f), 0.0f, 1.0f);
        T next{};
        if constexpr (std::is_integral_v<T>)
            next = static_cast<T>(std::lround(min_v + (max_v - min_v) * t));
        else
            next = static_cast<T>(min_v + (max_v - min_v) * t);
        changed = next != value;
        value = next;
    }

    const auto target = static_cast<float>(value - min_v) / std::max(1e-6f, static_cast<float>(max_v - min_v));
    auto& fill = g_slider_fill[id];
    fill = active ? target : approach(fill, target, 0.08f);
    const auto hover = animate(id, ImGui::IsItemHovered() || active, 0.14f);

    auto* draw = ImGui::GetWindowDrawList();
    const auto cy = (min.y + max.y) * 0.5f;
    const auto track_min = ImVec2{min.x + 8.0f, cy - 2.5f};
    const auto track_max = ImVec2{max.x - 8.0f, cy + 2.5f};
    draw->AddRectFilled(track_min, track_max, packed(ImVec4{1, 1, 1, 0.08f + hover * 0.04f}), 3.0f);
    const auto fill_x = track_min.x + (track_max.x - track_min.x) * fill;
    if (fill > 0.001f)
        gradient_rect(draw, track_min, {fill_x, track_max.y}, packed(mix(c.accent, {1, 1, 1, 1}, 0.15f)), packed(c.accent), 3.0f);
    const auto knob_r = 7.0f + hover * 1.5f;
    draw->AddCircleFilled({fill_x, cy + 1.0f}, knob_r + 1.0f, IM_COL32(0, 0, 0, 60), 24);
    draw->AddCircleFilled({fill_x, cy}, knob_r, IM_COL32(250, 250, 252, 255), 24);
    draw->AddCircleFilled({fill_x, cy}, knob_r * 0.4f * hover, packed(c.accent), 16);
    end_row(row_start);
    return changed;
}
}

bool slider_row(const char* label, float& value, float min, float max, const char* format)
{
    char text[32];
    std::snprintf(text, sizeof(text), format, value);
    return slider_impl(label, value, min, max, text);
}

bool slider_row(const char* label, int& value, int min, int max, const char* suffix)
{
    char text[32];
    std::snprintf(text, sizeof(text), "%d%s", value, suffix);
    return slider_impl(label, value, min, max, text);
}

bool select_row(const char* label, int& value, std::span<const char* const> options)
{
    if (options.empty())
        return false;
    const auto& c = colors();
    const auto row_start = ImGui::GetCursorScreenPos();
    constexpr auto width = 150.0f;
    constexpr auto height = 30.0f;
    begin_row(label, width, height);
    value = std::clamp(value, 0, static_cast<int>(options.size()) - 1);

    if (ImGui::InvisibleButton("##select", {width, height}))
        ImGui::OpenPopup("##options");
    pointer_cursor_if_hovered();
    const auto id = ImGui::GetItemID();
    const auto open = ImGui::IsPopupOpen("##options");
    const auto hover_t = animate(id, ImGui::IsItemHovered());
    const auto open_t = animate(id + 1, open, 0.16f);
    const auto min = ImGui::GetItemRectMin();
    const auto max = ImGui::GetItemRectMax();
    auto* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(min, max, packed(mix(c.bg_control, ImVec4{38 / 255.f, 36 / 255.f, 48 / 255.f, 0.98f}, std::max(hover_t, open_t))), 9.0f);
    auto border = mix(mix(c.border, c.border_light, hover_t), c.accent, open_t * 0.65f);
    border.w = 0.08f + hover_t * 0.08f + open_t * 0.20f;
    draw->AddRect(min, max, packed(border), 9.0f);
    draw->AddText({min.x + 12.0f, min.y + (height - ImGui::GetTextLineHeight()) * 0.5f}, packed(c.text_main), options[value]);

    // Chevron rotates when open.
    const auto cc = ImVec2{max.x - 15.0f, min.y + height * 0.5f};
    const auto dir = 1.0f - 2.0f * open_t;
    const ImVec2 pts[]{{cc.x - 4.0f, cc.y - 2.0f * dir}, {cc.x, cc.y + 2.0f * dir}, {cc.x + 4.0f, cc.y - 2.0f * dir}};
    draw->AddPolyline(pts, 3, packed(c.text_muted), 0, 1.5f);

    bool changed = false;
    ImGui::SetNextWindowPos({min.x, max.y + 6.0f});
    ImGui::SetNextWindowSize({width, 0.0f});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {6.0f, 6.0f});
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {0.0f, 2.0f});
    if (ImGui::BeginPopup("##options"))
    {
        for (int i = 0; i < static_cast<int>(options.size()); ++i)
        {
            ImGui::PushID(i);
            ImGui::InvisibleButton("##opt", {ImGui::GetContentRegionAvail().x, 30.0f});
            pointer_cursor_if_hovered();
            const auto opt_min = ImGui::GetItemRectMin();
            const auto opt_max = ImGui::GetItemRectMax();
            const auto selected = i == value;
            const auto h = animate(ImGui::GetItemID(), ImGui::IsItemHovered(), 0.10f);
            auto* pd = ImGui::GetWindowDrawList();
            pd->AddRectFilled(opt_min, opt_max, packed(selected ? with_alpha(c.accent, 0.35f + h * 0.2f) : with_alpha(c.bg_hover, c.bg_hover.w * h)), 7.0f);
            pd->AddText({opt_min.x + 10.0f, opt_min.y + (30.0f - ImGui::GetTextLineHeight()) * 0.5f},
                        packed(selected ? ImVec4{1, 1, 1, 1} : c.text_main), options[i]);
            if (ImGui::IsItemClicked())
            {
                changed = value != i;
                value = i;
                ImGui::CloseCurrentPopup();
            }
            ImGui::PopID();
        }
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar(2);
    end_row(row_start);
    return changed;
}

bool color_row(const char* label, ImVec4& color)
{
    const auto row_start = ImGui::GetCursorScreenPos();
    constexpr auto size = 24.0f;
    begin_row(label, size, size);
    ImGui::InvisibleButton("##swatch", {size, size});
    pointer_cursor_if_hovered();
    const auto min = ImGui::GetItemRectMin();
    const auto max = ImGui::GetItemRectMax();
    const auto hover = animate(ImGui::GetItemID(), ImGui::IsItemHovered());
    auto* draw = ImGui::GetWindowDrawList();
    soft_shadow(draw, min, max, 7.0f, {0.0f, 2.0f}, 5.0f, with_alpha(color, 1.0f), 0.4f + hover * 0.4f);
    draw->AddRectFilled(min, max, packed(with_alpha(color, 1.0f)), 7.0f);
    draw->AddRect(min, max, IM_COL32(255, 255, 255, 40 + static_cast<int>(hover * 60)), 7.0f);
    if (ImGui::IsItemClicked())
        ImGui::OpenPopup("##picker");

    bool changed = false;
    ImGui::SetNextWindowPos({max.x - 230.0f, max.y + 8.0f});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {12.0f, 12.0f});
    if (ImGui::BeginPopup("##picker"))
    {
        ImGui::SetNextItemWidth(206.0f);
        changed = ImGui::ColorPicker4("##pick", &color.x,
                                      ImGuiColorEditFlags_NoSidePreview | ImGuiColorEditFlags_NoSmallPreview |
                                          ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_PickerHueBar);
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar();
    end_row(row_start);
    return changed;
}

bool accent_button(const char* label, ImVec2 size)
{
    const auto& c = colors();
    const auto text_size = ImGui::CalcTextSize(label, nullptr, true);
    if (size.x <= 0.0f)
        size.x = text_size.x + 36.0f;
    const auto clicked = ImGui::InvisibleButton(label, size);
    pointer_cursor_if_hovered();
    const auto id = ImGui::GetItemID();
    const auto hover = animate(id, ImGui::IsItemHovered());
    const auto press = animate(id + 1, ImGui::IsItemActive(), 0.06f);
    auto min = ImGui::GetItemRectMin();
    auto max = ImGui::GetItemRectMax();
    const auto shrink = press * 1.5f;
    min += {shrink, shrink};
    max -= {shrink, shrink};
    auto* draw = ImGui::GetWindowDrawList();
    soft_shadow(draw, min, max, 10.0f, {0.0f, 4.0f}, 9.0f, with_alpha(c.accent, 1.0f), 0.35f + hover * 0.4f);
    gradient_rect(draw, min, max, packed(mix(c.accent, {1, 1, 1, 1}, 0.12f + hover * 0.08f)), packed(c.accent), 10.0f);
    draw->AddText({(min.x + max.x - text_size.x) * 0.5f, (min.y + max.y - text_size.y) * 0.5f}, IM_COL32_WHITE, label,
                  ImGui::FindRenderedTextEnd(label));
    return clicked;
}
}
