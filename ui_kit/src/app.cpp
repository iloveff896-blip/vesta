#include "app.hpp"
#include "widgets.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>

namespace app
{
namespace
{
enum class page
{
    home,
    settings,
    appearance,
    about
};

struct state_t
{
    page current{page::home};
    float page_fade{1.0f};
    int settings_tab{};

    bool notifications{true};
    bool autostart{};
    bool sounds{true};
    bool telemetry{};
    bool compact{};
    float volume{65.0f};
    int refresh_rate{60};
    float opacity{0.9f};
    int language{};
    int quality{1};
    ImVec4 highlight{0.20f, 0.83f, 0.60f, 1.0f};
    int progress_ticks{};
} g;

constexpr std::array<const char*, 3> k_languages{"Русский", "English", "Deutsch"};
constexpr std::array<const char*, 4> k_quality{"Низкое", "Среднее", "Высокое", "Ультра"};

struct accent_preset
{
    const char* name;
    ImVec4 color;
};
constexpr std::array<accent_preset, 6> k_presets{{
    {"Violet", {124 / 255.f, 58 / 255.f, 237 / 255.f, 1.f}},
    {"Blue", {59 / 255.f, 130 / 255.f, 246 / 255.f, 1.f}},
    {"Cyan", {6 / 255.f, 182 / 255.f, 212 / 255.f, 1.f}},
    {"Green", {16 / 255.f, 185 / 255.f, 129 / 255.f, 1.f}},
    {"Rose", {244 / 255.f, 63 / 255.f, 94 / 255.f, 1.f}},
    {"Amber", {245 / 255.f, 158 / 255.f, 11 / 255.f, 1.f}},
}};

void set_page(page next)
{
    if (g.current != next)
    {
        g.current = next;
        g.page_fade = 0.0f;
    }
}

void draw_logo()
{
    const auto& c = ui::colors();
    auto* draw = ImGui::GetWindowDrawList();
    const auto pos = ImGui::GetCursorScreenPos();
    const auto min = pos + ImVec2{4.0f, 4.0f};
    const auto max = min + ImVec2{34.0f, 34.0f};
    ui::soft_shadow(draw, min, max, 10.0f, {0.0f, 4.0f}, 10.0f, ui::with_alpha(c.accent, 1.0f), 0.6f);
    ui::gradient_rect(draw, min, max, ui::packed(ui::mix(c.accent, {1, 1, 1, 1}, 0.25f)), ui::packed(c.accent), 10.0f, false);
    ImGui::PushFont(ui::fonts().title, 0.0f);
    const auto letter = ImGui::CalcTextSize("U");
    draw->AddText({(min.x + max.x - letter.x) * 0.5f, (min.y + max.y - letter.y) * 0.5f}, IM_COL32_WHITE, "U");
    draw->AddText({max.x + 12.0f, min.y + (34.0f - letter.y) * 0.5f}, ui::packed(c.text_main), "UI Kit");
    ImGui::PopFont();
    ImGui::Dummy({0.0f, 50.0f});
}

void draw_sidebar(ImVec2 origin, float height)
{
    const auto& c = ui::colors();
    constexpr float width = 220.0f;
    auto* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(origin, origin + ImVec2{width, height}, ui::packed(c.bg_panel), 18.0f, ImDrawFlags_RoundCornersLeft);
    draw->AddLine(origin + ImVec2{width, 0.0f}, origin + ImVec2{width, height}, ui::packed(c.border));

    ImGui::SetCursorScreenPos(origin + ImVec2{16.0f, 16.0f});
    ImGui::BeginChild("##sidebar", {width - 32.0f, height - 32.0f});
    draw_logo();

    ImGui::PushStyleColor(ImGuiCol_Text, c.text_muted);
    ImGui::TextUnformatted("МЕНЮ");
    ImGui::PopStyleColor();
    ImGui::Dummy({0.0f, 2.0f});

    if (ui::nav_button("Главная", g.current == page::home, 0))
        set_page(page::home);
    if (ui::nav_button("Настройки", g.current == page::settings, 1))
        set_page(page::settings);
    if (ui::nav_button("Оформление", g.current == page::appearance, 2))
        set_page(page::appearance);
    if (ui::nav_button("О программе", g.current == page::about, 3))
        set_page(page::about);

    // Profile block pinned to the bottom.
    const auto avail = ImGui::GetContentRegionAvail();
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + avail.y - 56.0f);
    const auto p = ImGui::GetCursorScreenPos();
    auto* cd = ImGui::GetWindowDrawList();
    cd->AddRectFilled(p, p + ImVec2{avail.x, 56.0f}, ui::packed(c.bg_card), 12.0f);
    cd->AddRect(p, p + ImVec2{avail.x, 56.0f}, ui::packed(c.border), 12.0f);
    cd->AddCircleFilled(p + ImVec2{28.0f, 28.0f}, 15.0f, ui::packed(ui::with_alpha(c.accent, 0.35f)), 32);
    cd->AddText(p + ImVec2{23.0f, 19.0f}, IM_COL32_WHITE, "A");
    cd->AddText(p + ImVec2{52.0f, 10.0f}, ui::packed(c.text_main), "Пользователь");
    cd->AddCircleFilled(p + ImVec2{56.0f, 39.0f}, 3.5f, IM_COL32(34, 197, 94, 255), 12);
    cd->AddText(p + ImVec2{64.0f, 30.0f}, ui::packed(c.text_muted), "в сети");
    ImGui::EndChild();
}

bool window_button(const char* id, int kind)
{
    const auto& c = ui::colors();
    ImGui::InvisibleButton(id, {30.0f, 30.0f});
    ui::pointer_cursor_if_hovered();
    const auto hover = ui::animate(ImGui::GetItemID(), ImGui::IsItemHovered());
    const auto min = ImGui::GetItemRectMin();
    const auto max = ImGui::GetItemRectMax();
    const auto center = (min + max) * 0.5f;
    auto* draw = ImGui::GetWindowDrawList();
    const auto bg = kind == 1 ? ImVec4{0.94f, 0.27f, 0.27f, 0.85f * hover} : ui::with_alpha(c.bg_hover, c.bg_hover.w * 1.5f * hover);
    draw->AddRectFilled(min, max, ui::packed(bg), 9.0f);
    const auto col = ui::packed(ui::mix(c.text_muted, {1, 1, 1, 1}, hover));
    if (kind == 1)
    {
        draw->AddLine(center - ImVec2{5, 5}, center + ImVec2{5, 5}, col, 1.6f);
        draw->AddLine(center + ImVec2{-5, 5}, center + ImVec2{5, -5}, col, 1.6f);
    }
    else
        draw->AddLine(center - ImVec2{5, 0}, center + ImVec2{5, 0}, col, 1.6f);
    return ImGui::IsItemClicked();
}

void header(const char* title, const char* subtitle, window_actions& actions)
{
    const auto& c = ui::colors();
    const auto start = ImGui::GetCursorScreenPos();
    const auto width = ImGui::GetContentRegionAvail().x;
    ImGui::PushFont(ui::fonts().title, 0.0f);
    ImGui::TextUnformatted(title);
    ImGui::PopFont();
    ImGui::PushStyleColor(ImGuiCol_Text, c.text_muted);
    ImGui::TextUnformatted(subtitle);
    ImGui::PopStyleColor();
    const auto after = ImGui::GetCursorScreenPos();

    ImGui::SetCursorScreenPos({start.x + width - 66.0f, start.y - 4.0f});
    actions.minimize = window_button("##min", 0);
    ImGui::SameLine(0.0f, 6.0f);
    actions.close = window_button("##close", 1);
    ImGui::SetCursorScreenPos(after + ImVec2{0.0f, 14.0f});
}

void stat_tile(const char* id, const char* caption, const char* value, float delta, float width)
{
    const auto& c = ui::colors();
    ImGui::InvisibleButton(id, {width, 92.0f});
    const auto hover = ui::animate(ImGui::GetItemID(), ImGui::IsItemHovered());
    const auto min = ImGui::GetItemRectMin() - ImVec2{0.0f, hover * 2.0f};
    const auto max = ImGui::GetItemRectMax() - ImVec2{0.0f, hover * 2.0f};
    auto* draw = ImGui::GetWindowDrawList();
    if (hover > 0.01f)
        ui::soft_shadow(draw, min, max, 14.0f, {0.0f, 6.0f}, 10.0f, ui::with_alpha(c.accent, 1.0f), hover * 0.35f);
    draw->AddRectFilled(min, max, ui::packed(c.bg_card), 14.0f);
    draw->AddRect(min, max, ui::packed(ui::mix(c.border, ui::with_alpha(c.accent, 0.5f), hover)), 14.0f);
    draw->AddText(min + ImVec2{16.0f, 14.0f}, ui::packed(c.text_muted), caption);
    ImGui::PushFont(ui::fonts().title, 0.0f);
    draw->AddText(min + ImVec2{16.0f, 38.0f}, ui::packed(c.text_main), value);
    ImGui::PopFont();
    char text[24];
    std::snprintf(text, sizeof(text), "%+.1f%%", delta);
    const auto good = delta >= 0.0f;
    const auto tw = ImGui::CalcTextSize(text).x;
    const auto pill_min = ImVec2{max.x - tw - 30.0f, min.y + 12.0f};
    const auto pill_col = good ? ImVec4{0.13f, 0.77f, 0.37f, 1.0f} : ImVec4{0.94f, 0.27f, 0.27f, 1.0f};
    draw->AddRectFilled(pill_min, {max.x - 12.0f, pill_min.y + 22.0f}, ui::packed(ui::with_alpha(pill_col, 0.18f)), 11.0f);
    draw->AddText(pill_min + ImVec2{9.0f, 3.0f}, ui::packed(pill_col), text);
}

void activity_chart(float width, float height)
{
    const auto& c = ui::colors();
    const auto min = ImGui::GetCursorScreenPos();
    const auto max = min + ImVec2{width, height};
    ImGui::Dummy({width, height});
    auto* draw = ImGui::GetWindowDrawList();
    constexpr int bars = 14;
    const auto gap = 8.0f;
    const auto bar_w = (width - gap * (bars - 1)) / bars;
    const auto time = static_cast<float>(ImGui::GetTime());
    for (int i = 0; i < bars; ++i)
    {
        const auto value = 0.35f + 0.25f * std::sin(i * 0.9f) + 0.15f * std::sin(time * 1.3f + i * 0.6f) + 0.2f;
        const auto h = std::clamp(value, 0.1f, 1.0f) * height;
        const auto x = min.x + i * (bar_w + gap);
        const auto bar_min = ImVec2{x, max.y - h};
        const auto bar_max = ImVec2{x + bar_w, max.y};
        draw->AddRectFilled({x, min.y}, bar_max, ui::packed(ImVec4{1, 1, 1, 0.03f}), 6.0f);
        ui::gradient_rect(draw, bar_min, bar_max, ui::packed(ui::mix(c.accent, {1, 1, 1, 1}, 0.25f)),
                          ui::packed(ui::with_alpha(c.accent, 0.35f)), 6.0f, false);
    }
}

void progress_bar(const char* label, float value, float width)
{
    const auto& c = ui::colors();
    ImGui::TextUnformatted(label);
    const auto min = ImGui::GetCursorScreenPos();
    ImGui::Dummy({width, 8.0f});
    auto* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(min, min + ImVec2{width, 8.0f}, ui::packed(ImVec4{1, 1, 1, 0.07f}), 4.0f);
    ui::gradient_rect(draw, min, min + ImVec2{width * std::clamp(value, 0.02f, 1.0f), 8.0f},
                      ui::packed(c.accent), ui::packed(ui::mix(c.accent, {1, 1, 1, 1}, 0.35f)), 4.0f);
    ImGui::Dummy({0.0f, 10.0f});
}

void page_home(float width)
{
    const auto tile_w = (width - 40.0f) / 3.0f;
    stat_tile("##t1", "Активные задачи", "128", 12.4f, tile_w);
    ImGui::SameLine(0.0f, 20.0f);
    stat_tile("##t2", "Время работы", "36 ч", 4.1f, tile_w);
    ImGui::SameLine(0.0f, 20.0f);
    stat_tile("##t3", "Ошибки", "3", -18.0f, tile_w);
    ImGui::Dummy({0.0f, 12.0f});

    const auto col_w = (width - 20.0f) * 0.5f;
    const auto top = ImGui::GetCursorScreenPos();
    ui::begin_card("##activity", "Активность", col_w);
    activity_chart(ImGui::GetContentRegionAvail().x, 150.0f);
    ui::end_card();

    ImGui::SetCursorScreenPos(top + ImVec2{col_w + 20.0f, 0.0f});
    ui::begin_card("##quick", "Быстрые настройки", col_w);
    ui::toggle_row("Уведомления", g.notifications);
    ui::toggle_row("Звуки интерфейса", g.sounds);
    ui::toggle_row("Компактный режим", g.compact);
    ui::slider_row("Громкость", g.volume, 0.0f, 100.0f, "%.0f%%");
    ui::end_card();

    ImGui::Dummy({0.0f, 6.0f});
    ui::begin_card("##progress", "Прогресс", width);
    const auto inner = ImGui::GetContentRegionAvail().x;
    const auto t = static_cast<float>(ImGui::GetTime());
    progress_bar("Синхронизация", 0.5f + 0.5f * std::sin(t * 0.7f), inner);
    progress_bar("Загрузка ресурсов", 0.82f, inner);
    ui::end_card();
}

void page_settings(float width)
{
    if (ui::tab_button("Общие", g.settings_tab == 0))
        g.settings_tab = 0;
    ImGui::SameLine(0.0f, 8.0f);
    if (ui::tab_button("Производительность", g.settings_tab == 1))
        g.settings_tab = 1;
    ImGui::SameLine(0.0f, 8.0f);
    if (ui::tab_button("Приватность", g.settings_tab == 2))
        g.settings_tab = 2;
    ImGui::Dummy({0.0f, 10.0f});

    const auto col_w = (width - 20.0f) * 0.5f;
    const auto top = ImGui::GetCursorScreenPos();
    switch (g.settings_tab)
    {
        case 0:
            ui::begin_card("##general", "Основное", col_w);
            ui::select_row("Язык", g.language, k_languages);
            ui::toggle_row("Автозапуск", g.autostart);
            ui::toggle_row("Уведомления", g.notifications);
            ui::end_card();
            ImGui::SetCursorScreenPos(top + ImVec2{col_w + 20.0f, 0.0f});
            ui::begin_card("##sound", "Звук", col_w);
            ui::toggle_row("Звуки интерфейса", g.sounds);
            ui::slider_row("Громкость", g.volume, 0.0f, 100.0f, "%.0f%%");
            ui::end_card();
            break;
        case 1:
            ui::begin_card("##perf", "Рендер", col_w);
            ui::select_row("Качество", g.quality, k_quality);
            ui::slider_row("Частота кадров", g.refresh_rate, 30, 240, " FPS");
            ui::end_card();
            ImGui::SetCursorScreenPos(top + ImVec2{col_w + 20.0f, 0.0f});
            ui::begin_card("##actions", "Действия", col_w);
            ImGui::Dummy({0.0f, 6.0f});
            if (ui::accent_button("Сбросить кэш", {ImGui::GetContentRegionAvail().x, 38.0f}))
                ++g.progress_ticks;
            ImGui::Dummy({0.0f, 6.0f});
            ImGui::PushStyleColor(ImGuiCol_Text, ui::colors().text_muted);
            ImGui::Text("Сброшено раз: %d", g.progress_ticks);
            ImGui::PopStyleColor();
            ui::end_card();
            break;
        default:
            ui::begin_card("##privacy", "Данные", width);
            ui::toggle_row("Отправлять анонимную статистику", g.telemetry);
            ui::toggle_row("Сохранять историю", g.compact);
            ui::end_card();
            break;
    }
}

void page_appearance(float width)
{
    auto& c = ui::colors();
    const auto col_w = (width - 20.0f) * 0.5f;
    const auto top = ImGui::GetCursorScreenPos();

    ui::begin_card("##accent", "Акцентный цвет", col_w);
    ImGui::Dummy({0.0f, 4.0f});
    for (std::size_t i = 0; i < k_presets.size(); ++i)
    {
        ImGui::PushID(static_cast<int>(i));
        if (i)
            ImGui::SameLine(0.0f, 10.0f);
        ImGui::InvisibleButton("##preset", {34.0f, 34.0f});
        ui::pointer_cursor_if_hovered();
        const auto hover = ui::animate(ImGui::GetItemID(), ImGui::IsItemHovered());
        const auto min = ImGui::GetItemRectMin();
        const auto max = ImGui::GetItemRectMax();
        const auto center = (min + max) * 0.5f;
        auto* draw = ImGui::GetWindowDrawList();
        const auto& preset = k_presets[i].color;
        const auto selected = std::abs(preset.x - c.accent.x) + std::abs(preset.y - c.accent.y) + std::abs(preset.z - c.accent.z) < 0.01f;
        draw->AddCircleFilled(center, 13.0f + hover * 1.5f, ui::packed(preset), 32);
        if (selected)
            draw->AddCircle(center, 16.5f, IM_COL32(255, 255, 255, 200), 32, 2.0f);
        if (ImGui::IsItemClicked())
        {
            c.accent = preset;
            ui::apply_style();
        }
        ImGui::PopID();
    }
    ImGui::Dummy({0.0f, 8.0f});
    if (ui::color_row("Свой цвет", c.accent))
        ui::apply_style();
    ui::end_card();

    ImGui::SetCursorScreenPos(top + ImVec2{col_w + 20.0f, 0.0f});
    ui::begin_card("##window", "Окно", col_w);
    if (ui::slider_row("Прозрачность карточек", g.opacity, 0.3f, 1.0f, "%.2f"))
        c.bg_card.w = g.opacity * 0.85f;
    ui::color_row("Цвет подсветки", g.highlight);
    ui::toggle_row("Компактный режим", g.compact);
    ui::end_card();

    ImGui::Dummy({0.0f, 6.0f});
    ui::begin_card("##preview", "Предпросмотр", width);
    ImGui::Dummy({0.0f, 4.0f});
    ui::accent_button("Основная кнопка");
    ImGui::SameLine(0.0f, 10.0f);
    static int tab = 0;
    if (ui::tab_button("Вкладка 1", tab == 0))
        tab = 0;
    ImGui::SameLine(0.0f, 8.0f);
    if (ui::tab_button("Вкладка 2", tab == 1))
        tab = 1;
    ImGui::Dummy({0.0f, 6.0f});
    ui::end_card();
}

void page_about(float width)
{
    const auto& c = ui::colors();
    ui::begin_card("##about", "О программе", width);
    ImGui::PushStyleColor(ImGuiCol_Text, c.text_muted);
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x);
    ImGui::TextUnformatted("Набор виджетов на Dear ImGui + DirectX 11: анимированные переключатели, "
                           "слайдеры, выпадающие списки, карточки, вкладки и выбор цвета.");
    ImGui::Dummy({0.0f, 6.0f});
    ImGui::Text("Dear ImGui %s", IMGUI_VERSION);
    ImGui::Text("FPS: %.0f", ImGui::GetIO().Framerate);
    ImGui::PopTextWrapPos();
    ImGui::PopStyleColor();
    ImGui::Dummy({0.0f, 6.0f});
    ui::end_card();
}
}

window_actions draw(ImVec2 display)
{
    const auto& c = ui::colors();
    window_actions actions{};

    ImGui::SetNextWindowPos({0.0f, 0.0f});
    ImGui::SetNextWindowSize(display);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::Begin("##root", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus |
                     ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    auto* bg = ImGui::GetWindowDrawList();
    ui::gradient_rect(bg, {0.0f, 0.0f}, display, ui::packed(c.bg_base),
                      ui::packed(ui::mix(c.bg_base, c.accent, 0.06f)), 0.0f, false);

    draw_sidebar({0.0f, 0.0f}, display.y);

    constexpr float sidebar = 220.0f;
    constexpr float pad = 28.0f;
    const auto content_w = display.x - sidebar - pad * 2.0f;
    ImGui::SetCursorScreenPos({sidebar + pad, pad - 4.0f});
    ImGui::BeginChild("##content", {content_w, display.y - pad - 4.0f}, ImGuiChildFlags_None, ImGuiWindowFlags_NoScrollbar);

    static constexpr const char* titles[]{"Главная", "Настройки", "Оформление", "О программе"};
    static constexpr const char* subtitles[]{"Обзор и быстрые действия", "Параметры приложения",
                                             "Цвета и внешний вид", "Информация о сборке"};
    const auto index = static_cast<int>(g.current);
    header(titles[index], subtitles[index], actions);

    // Page transition: fade + slight upward slide.
    g.page_fade = ui::approach(g.page_fade, 1.0f, 0.18f);
    const auto ease = 1.0f - std::pow(1.0f - g.page_fade, 3.0f);
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (1.0f - ease) * 12.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, std::max(ease, 0.01f));
    ImGui::BeginChild("##page", {content_w, 0.0f}, ImGuiChildFlags_None, ImGuiWindowFlags_None);
    const auto width = ImGui::GetContentRegionAvail().x - 6.0f;
    switch (g.current)
    {
        case page::home: page_home(width); break;
        case page::settings: page_settings(width); break;
        case page::appearance: page_appearance(width); break;
        case page::about: page_about(width); break;
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::EndChild();

    ImGui::End();
    ImGui::PopStyleVar(2);
    return actions;
}
}
