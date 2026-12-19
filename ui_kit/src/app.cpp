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
    about,
    count
};

struct state_t
{
    page current{page::home};
    float page_fade{1.0f};
    int settings_tab{};

    // Sliding indicator of the top navigation.
    float nav_x{-1.0f}, nav_vx{};
    float nav_w{}, nav_vw{};

    bool debug{};
    bool notifications{true};
    bool autostart{};
    bool sounds{true};
    bool telemetry{};
    bool history{true};
    float volume{65.0f};
    int refresh_rate{60};
    int language{};
    int quality{1};
    int reset_count{};
} g;

constexpr std::array<const char*, static_cast<int>(page::count)> k_pages{"Главная", "Настройки", "Оформление",
                                                                        "О программе"};
constexpr std::array<const char*, 3> k_languages{"Русский", "English", "Deutsch"};
constexpr std::array<const char*, 4> k_quality{"Низкое", "Среднее", "Высокое", "Ультра"};
constexpr std::array<ImVec4, 6> k_accents{{
    {16 / 255.f, 185 / 255.f, 129 / 255.f, 1.f}, // emerald
    {59 / 255.f, 130 / 255.f, 246 / 255.f, 1.f}, // blue
    {124 / 255.f, 58 / 255.f, 237 / 255.f, 1.f}, // violet
    {6 / 255.f, 182 / 255.f, 212 / 255.f, 1.f},  // cyan
    {244 / 255.f, 63 / 255.f, 94 / 255.f, 1.f},  // rose
    {245 / 255.f, 158 / 255.f, 11 / 255.f, 1.f}, // amber
}};

void set_page(page next)
{
    if (g.current != next)
    {
        g.current = next;
        g.page_fade = 0.0f;
    }
}

void draw_background(ImVec2 display)
{
    const auto& c = ui::colors();
    auto* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled({0, 0}, display, ui::packed(c.bg_base));

    // Soft accent glow behind the top bar.
    for (int i = 0; i < 10; ++i)
    {
        const auto r = 120.0f + i * 40.0f;
        draw->AddCircleFilled({display.x * 0.5f, -60.0f}, r, ui::packed(ui::with_alpha(c.accent, 0.012f)), 64);
    }

    // Dot grid.
    constexpr float step = 22.0f;
    const auto dot = ui::packed(c.dot);
    for (float y = step * 0.5f; y < display.y; y += step)
        for (float x = step * 0.5f; x < display.x; x += step)
            draw->AddRectFilled({x, y}, {x + 1.6f, y + 1.6f}, dot);
}

void draw_logo(ImVec2 pos)
{
    const auto& c = ui::colors();
    auto* draw = ImGui::GetWindowDrawList();
    const auto min = pos;
    const auto max = min + ImVec2{32.0f, 32.0f};
    ui::soft_shadow(draw, min, max, 10.0f, {0.0f, 4.0f}, 10.0f, ui::with_alpha(c.accent, 1.0f), 0.55f);
    ui::gradient_rect(draw, min, max, ui::packed(ui::mix(c.accent, {1, 1, 1, 1}, 0.25f)), ui::packed(c.accent), 10.0f, false);
    ImGui::PushFont(ui::fonts().title, 0.0f);
    const auto letter = ImGui::CalcTextSize("U");
    draw->AddText({(min.x + max.x - letter.x) * 0.5f, (min.y + max.y - letter.y) * 0.5f}, IM_COL32_WHITE, "U");
    draw->AddText({max.x + 10.0f, min.y + (32.0f - letter.y) * 0.5f}, ui::packed(c.text_main), "UI Kit");
    ImGui::PopFont();
}

// Floating capsule navigation with a spring-animated indicator.
void draw_top_nav(float center_x, float y)
{
    const auto& c = ui::colors();
    constexpr float height = 40.0f;
    constexpr float pad = 4.0f;

    std::array<float, k_pages.size()> widths{};
    float total = pad * 2.0f;
    for (std::size_t i = 0; i < k_pages.size(); ++i)
    {
        widths[i] = ImGui::CalcTextSize(k_pages[i]).x + 32.0f;
        total += widths[i];
    }
    const auto min = ImVec2{std::floor(center_x - total * 0.5f), y};
    const auto max = min + ImVec2{total, height};
    auto* draw = ImGui::GetWindowDrawList();
    ui::soft_shadow(draw, min, max, height * 0.5f, {0.0f, 6.0f}, 14.0f, {0, 0, 0, 1}, 0.35f);
    draw->AddRectFilled(min, max, ui::packed(c.bg_panel), height * 0.5f);
    draw->AddRect(min, max, ui::packed(c.border_light), height * 0.5f);

    // Target indicator rect.
    float x = min.x + pad;
    float target_x = x, target_w = widths[0];
    for (std::size_t i = 0; i < k_pages.size(); ++i)
    {
        if (static_cast<int>(i) == static_cast<int>(g.current))
        {
            target_x = x;
            target_w = widths[i];
        }
        x += widths[i];
    }
    if (g.nav_x < 0.0f)
    {
        g.nav_x = target_x;
        g.nav_w = target_w;
    }
    ui::spring_to(g.nav_x, g.nav_vx, target_x);
    ui::spring_to(g.nav_w, g.nav_vw, target_w);
    const auto ind_min = ImVec2{g.nav_x, min.y + pad};
    const auto ind_max = ImVec2{g.nav_x + g.nav_w, max.y - pad};
    ui::soft_shadow(draw, ind_min, ind_max, height * 0.5f, {0.0f, 3.0f}, 8.0f, ui::with_alpha(c.accent, 1.0f), 0.55f);
    ui::gradient_rect(draw, ind_min, ind_max, ui::packed(ui::mix(c.accent, {1, 1, 1, 1}, 0.15f)), ui::packed(c.accent),
                      (height - pad * 2.0f) * 0.5f);

    x = min.x + pad;
    for (std::size_t i = 0; i < k_pages.size(); ++i)
    {
        ImGui::SetCursorScreenPos({x, min.y + pad});
        ImGui::PushID(static_cast<int>(i));
        if (ImGui::InvisibleButton("##nav", {widths[i], height - pad * 2.0f}))
            set_page(static_cast<page>(i));
        ui::pointer_cursor_if_hovered();
        const auto hover = ui::animate(ImGui::GetItemID(), ImGui::IsItemHovered());
        // Text turns white where the indicator covers it.
        const auto overlap = std::clamp((std::min(x + widths[i], ind_max.x) - std::max(x, ind_min.x)) / widths[i], 0.0f, 1.0f);
        const auto text = ui::mix(ui::mix(c.text_muted, c.text_main, hover), {1, 1, 1, 1}, overlap);
        const auto ts = ImGui::CalcTextSize(k_pages[i]);
        draw->AddText({x + (widths[i] - ts.x) * 0.5f, min.y + (height - ts.y) * 0.5f}, ui::packed(text), k_pages[i]);
        ImGui::PopID();
        x += widths[i];
    }
}

bool icon_button(const char* id, int kind)
{
    const auto& c = ui::colors();
    ImGui::InvisibleButton(id, {34.0f, 34.0f});
    ui::pointer_cursor_if_hovered();
    const auto hover = ui::animate(ImGui::GetItemID(), ImGui::IsItemHovered());
    const auto min = ImGui::GetItemRectMin();
    const auto max = ImGui::GetItemRectMax();
    const auto center = (min + max) * 0.5f;
    auto* draw = ImGui::GetWindowDrawList();
    const auto bg = kind == 1 ? ImVec4{0.94f, 0.27f, 0.27f, 0.90f * hover} : ui::with_alpha(c.bg_hover, c.bg_hover.w * 2.0f * hover);
    draw->AddRectFilled(min, max, ui::packed(bg), 17.0f);
    const auto col = ui::packed(kind == 1 ? ui::mix(c.text_muted, {1, 1, 1, 1}, hover) : ui::mix(c.text_muted, c.text_main, hover));
    switch (kind)
    {
        case 1: // close
            draw->AddLine(center - ImVec2{5, 5}, center + ImVec2{5, 5}, col, 1.6f);
            draw->AddLine(center + ImVec2{-5, 5}, center + ImVec2{5, -5}, col, 1.6f);
            break;
        case 2: // theme: sun in dark mode, moon in light mode
            if (ui::settings().light)
            {
                draw->AddCircleFilled(center, 7.0f, col, 24);
                draw->AddCircleFilled(center + ImVec2{3.5f, -3.0f}, 6.0f, ui::packed(ui::mix(c.bg_base, bg, bg.w)), 24);
            }
            else
            {
                draw->AddCircle(center, 4.0f, col, 20, 1.6f);
                for (int i = 0; i < 8; ++i)
                {
                    const auto a = i * IM_PI / 4.0f;
                    const auto d = ImVec2{std::cos(a), std::sin(a)};
                    draw->AddLine(center + d * 6.5f, center + d * 8.5f, col, 1.6f);
                }
            }
            break;
        default: // minimize
            draw->AddLine(center - ImVec2{5, 0}, center + ImVec2{5, 0}, col, 1.6f);
            break;
    }
    return ImGui::IsItemClicked();
}

void stat_tile(const char* id, const char* caption, const char* value, float delta, float width)
{
    const auto& c = ui::colors();
    ImGui::InvisibleButton(id, {width, 96.0f});
    const auto hover = ui::animate(ImGui::GetItemID(), ImGui::IsItemHovered());
    const auto lift = ImVec2{0.0f, hover * 3.0f};
    const auto min = ImGui::GetItemRectMin() - lift;
    const auto max = ImGui::GetItemRectMax() - lift;
    auto* draw = ImGui::GetWindowDrawList();
    ui::soft_shadow(draw, min, max, 16.0f, {0.0f, 6.0f + hover * 4.0f}, 12.0f,
                    ui::mix({0, 0, 0, 1}, ui::with_alpha(c.accent, 1.0f), hover), 0.25f + hover * 0.25f);
    draw->AddRectFilled(min, max, ui::packed(c.bg_card), 16.0f);
    draw->AddRect(min, max, ui::packed(ui::mix(c.border, ui::with_alpha(c.accent, 0.6f), hover)), 16.0f);
    draw->AddText(min + ImVec2{16.0f, 14.0f}, ui::packed(c.text_muted), caption);
    ImGui::PushFont(ui::fonts().title, 0.0f);
    draw->AddText(min + ImVec2{16.0f, 40.0f}, ui::packed(c.text_main), value);
    ImGui::PopFont();
    char text[24];
    std::snprintf(text, sizeof(text), "%+.1f%%", delta);
    const auto pill = delta >= 0.0f ? ImVec4{0.13f, 0.77f, 0.37f, 1.0f} : ImVec4{0.94f, 0.27f, 0.27f, 1.0f};
    const auto tw = ImGui::CalcTextSize(text).x;
    const auto pill_min = ImVec2{max.x - tw - 30.0f, min.y + 12.0f};
    draw->AddRectFilled(pill_min, {max.x - 12.0f, pill_min.y + 22.0f}, ui::packed(ui::with_alpha(pill, 0.16f)), 11.0f);
    draw->AddText(pill_min + ImVec2{9.0f, 3.0f}, ui::packed(pill), text);
}

void activity_chart(float width, float height)
{
    const auto& c = ui::colors();
    const auto min = ImGui::GetCursorScreenPos();
    const auto max = min + ImVec2{width, height};
    ImGui::Dummy({width, height});
    auto* draw = ImGui::GetWindowDrawList();
    constexpr int bars = 14;
    constexpr float gap = 8.0f;
    const auto bar_w = (width - gap * (bars - 1)) / bars;
    const auto time = static_cast<float>(ImGui::GetTime());
    for (int i = 0; i < bars; ++i)
    {
        const auto value = 0.55f + 0.25f * std::sin(i * 0.9f) + 0.15f * std::sin(time * 1.3f + i * 0.6f);
        const auto h = std::clamp(value, 0.1f, 1.0f) * height;
        const auto x = min.x + i * (bar_w + gap);
        draw->AddRectFilled({x, min.y}, {x + bar_w, max.y}, ui::packed(ui::with_alpha(c.track, c.track.w * 0.5f)), 6.0f);
        ui::gradient_rect(draw, {x, max.y - h}, {x + bar_w, max.y}, ui::packed(ui::mix(c.accent, {1, 1, 1, 1}, 0.25f)),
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
    draw->AddRectFilled(min, min + ImVec2{width, 8.0f}, ui::packed(c.track), 4.0f);
    ui::gradient_rect(draw, min, min + ImVec2{width * std::clamp(value, 0.02f, 1.0f), 8.0f}, ui::packed(c.accent),
                      ui::packed(ui::mix(c.accent, {1, 1, 1, 1}, 0.35f)), 4.0f);
    ImGui::Dummy({0.0f, 10.0f});
}

// Two cards side by side; the cursor ends below the taller one.
template<typename L, typename R>
void two_columns(float width, L&& left, R&& right)
{
    const auto col_w = (width - 20.0f) * 0.5f;
    const auto top = ImGui::GetCursorScreenPos();
    left(col_w);
    const auto left_bottom = ImGui::GetCursorScreenPos().y;
    ImGui::SetCursorScreenPos(top + ImVec2{col_w + 20.0f, 0.0f});
    right(col_w);
    const auto bottom = std::max(left_bottom, ImGui::GetCursorScreenPos().y);
    ImGui::SetCursorScreenPos({top.x, bottom});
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
    ImGui::Dummy({0.0f, 14.0f});

    two_columns(
        width,
        [](float w)
        {
            ui::begin_card("##activity", "Активность", w);
            activity_chart(ImGui::GetContentRegionAvail().x, 150.0f);
            ui::end_card();
        },
        [](float w)
        {
            ui::begin_card("##quick", "Быстрые настройки", w);
            ui::toggle_row("Уведомления", g.notifications);
            ui::toggle_row("Звуки интерфейса", g.sounds);
            ui::toggle_row("Светлая тема", ui::settings().light);
            ui::slider_row("Громкость", g.volume, 0.0f, 100.0f, "%.0f%%");
            ui::end_card();
        });

    ui::begin_card("##progress", "Прогресс", width);
    const auto inner = ImGui::GetContentRegionAvail().x;
    const auto t = static_cast<float>(ImGui::GetTime());
    progress_bar("Синхронизация", 0.5f + 0.5f * std::sin(t * 0.7f), inner);
    progress_bar("Загрузка ресурсов", 0.82f, inner);
    ui::end_card();
}

void page_settings(float width)
{
    constexpr const char* tabs[]{"Общие", "Производительность", "Приватность"};
    for (int i = 0; i < 3; ++i)
    {
        if (i)
            ImGui::SameLine(0.0f, 8.0f);
        if (ui::tab_button(tabs[i], g.settings_tab == i))
            g.settings_tab = i;
    }
    ImGui::Dummy({0.0f, 10.0f});

    switch (g.settings_tab)
    {
        case 0:
            two_columns(
                width,
                [](float w)
                {
                    ui::begin_card("##general", "Основное", w);
                    ui::select_row("Язык", g.language, k_languages);
                    ui::toggle_row("Автозапуск", g.autostart);
                    ui::toggle_row("Уведомления", g.notifications);
                    ui::toggle_row("Режим отладки (F3)", g.debug);
                    ui::end_card();
                },
                [](float w)
                {
                    ui::begin_card("##sound", "Звук", w);
                    ui::toggle_row("Звуки интерфейса", g.sounds);
                    ui::slider_row("Громкость", g.volume, 0.0f, 100.0f, "%.0f%%");
                    ui::end_card();
                });
            break;
        case 1:
            two_columns(
                width,
                [](float w)
                {
                    ui::begin_card("##perf", "Рендер", w);
                    ui::select_row("Качество", g.quality, k_quality);
                    ui::slider_row("Частота кадров", g.refresh_rate, 30, 240, " FPS");
                    ui::end_card();
                },
                [](float w)
                {
                    ui::begin_card("##actions", "Действия", w);
                    ImGui::Dummy({0.0f, 6.0f});
                    if (ui::accent_button("Сбросить кэш", {ImGui::GetContentRegionAvail().x, 38.0f}))
                        ++g.reset_count;
                    ImGui::Dummy({0.0f, 6.0f});
                    ImGui::PushStyleColor(ImGuiCol_Text, ui::colors().text_muted);
                    ImGui::Text("Сброшено раз: %d", g.reset_count);
                    ImGui::PopStyleColor();
                    ui::end_card();
                });
            break;
        default:
            ui::begin_card("##privacy", "Данные", width);
            ui::toggle_row("Отправлять анонимную статистику", g.telemetry);
            ui::toggle_row("Сохранять историю", g.history);
            ui::end_card();
            break;
    }
}

void page_appearance(float width)
{
    auto& s = ui::settings();
    two_columns(
        width,
        [&](float w)
        {
            ui::begin_card("##theme", "Тема", w);
            ui::toggle_row("Светлая тема", s.light);
            ImGui::Dummy({0.0f, 4.0f});
            for (std::size_t i = 0; i < k_accents.size(); ++i)
            {
                ImGui::PushID(static_cast<int>(i));
                if (i)
                    ImGui::SameLine(0.0f, 10.0f);
                ImGui::InvisibleButton("##accent", {32.0f, 32.0f});
                ui::pointer_cursor_if_hovered();
                const auto hover = ui::animate(ImGui::GetItemID(), ImGui::IsItemHovered());
                const auto& preset = k_accents[i];
                const auto selected = std::abs(preset.x - s.accent.x) + std::abs(preset.y - s.accent.y) +
                                          std::abs(preset.z - s.accent.z) < 0.01f;
                const auto pick = ui::animate(ImGui::GetItemID() + 1, selected, 0.12f);
                const auto center = (ImGui::GetItemRectMin() + ImGui::GetItemRectMax()) * 0.5f;
                auto* draw = ImGui::GetWindowDrawList();
                draw->AddCircleFilled(center, 12.0f + hover * 1.5f - pick * 2.0f, ui::packed(preset), 32);
                if (pick > 0.01f)
                    draw->AddCircle(center, 15.0f, ui::packed(ui::with_alpha(preset, pick)), 32, 2.0f);
                if (ImGui::IsItemClicked())
                    s.accent = preset;
                ImGui::PopID();
            }
            ImGui::Dummy({0.0f, 6.0f});
            ui::color_row("Свой цвет", s.accent);
            ui::end_card();
        },
        [&](float w)
        {
            ui::begin_card("##glass", "Стекло", w);
            ui::slider_row("Прозрачность карточек", s.card_alpha, 0.35f, 0.95f, "%.2f");
            ui::toggle_row("Режим отладки (F3)", g.debug);
            ui::end_card();
        });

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
    ui::begin_card("##about", "О программе", width);
    ImGui::PushStyleColor(ImGuiCol_Text, ui::colors().text_muted);
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + ImGui::GetContentRegionAvail().x);
    ImGui::TextUnformatted("Набор виджетов на Dear ImGui + DirectX 11: анимированные переключатели, "
                           "слайдеры, выпадающие списки, карточки, вкладки, выбор цвета, светлая и тёмная темы.");
    ImGui::Dummy({0.0f, 6.0f});
    ImGui::Text("Dear ImGui %s", IMGUI_VERSION);
    ImGui::PopTextWrapPos();
    ImGui::PopStyleColor();
    ImGui::Dummy({0.0f, 6.0f});
    ui::end_card();
}

void draw_debug_overlay(ImVec2 display)
{
    const auto& c = ui::colors();
    const auto& io = ImGui::GetIO();
    char text[160];
    std::snprintf(text, sizeof(text), "FPS %.0f   %.2f ms\nВершин %d   Индексов %d\nОкон %d", io.Framerate,
                  1000.0f / std::max(io.Framerate, 1.0f), io.MetricsRenderVertices, io.MetricsRenderIndices,
                  io.MetricsRenderWindows);
    const auto size = ImGui::CalcTextSize(text) + ImVec2{24.0f, 20.0f};
    const auto min = ImVec2{16.0f, display.y - size.y - 16.0f};
    auto* draw = ImGui::GetForegroundDrawList();
    draw->AddRectFilled(min, min + size, ui::packed(ui::with_alpha(c.bg_panel, 0.95f)), 12.0f);
    draw->AddRect(min, min + size, ui::packed(ui::with_alpha(c.accent, 0.6f)), 12.0f);
    draw->AddText(min + ImVec2{12.0f, 10.0f}, ui::packed(c.text_main), text);
}
}

window_actions draw(ImVec2 display)
{
    window_actions actions{};
    if (ImGui::IsKeyPressed(ImGuiKey_F3, false))
        g.debug = !g.debug;

    ImGui::SetNextWindowPos({0.0f, 0.0f});
    ImGui::SetNextWindowSize(display);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::Begin("##root", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus |
                     ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
                     ImGuiWindowFlags_NoBackground);

    draw_background(display);

    // Top bar: logo, capsule navigation, window controls.
    draw_logo({24.0f, 20.0f});
    draw_top_nav(display.x * 0.5f, 16.0f);
    ImGui::SetCursorScreenPos({display.x - 24.0f - 34.0f * 3.0f - 12.0f, 19.0f});
    if (icon_button("##theme", 2))
        ui::settings().light = !ui::settings().light;
    ImGui::SameLine(0.0f, 6.0f);
    actions.minimize = icon_button("##min", 0);
    ImGui::SameLine(0.0f, 6.0f);
    actions.close = icon_button("##close", 1);

    // Page content with fade + slide transition.
    constexpr float pad = 32.0f;
    const auto top = k_drag_height + 8.0f;
    const auto content_w = display.x - pad * 2.0f;
    g.page_fade = ui::approach(g.page_fade, 1.0f, 0.18f);
    const auto ease = 1.0f - std::pow(1.0f - g.page_fade, 3.0f);
    ImGui::SetCursorScreenPos({pad, top + (1.0f - ease) * 14.0f});
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, std::max(ease, 0.01f));
    ImGui::BeginChild("##page", {content_w + 8.0f, display.y - top - 16.0f});

    const auto& c = ui::colors();
    ImGui::PushFont(ui::fonts().title, 0.0f);
    ImGui::TextUnformatted(k_pages[static_cast<int>(g.current)]);
    ImGui::PopFont();
    constexpr const char* subtitles[]{"Обзор и быстрые действия", "Параметры приложения", "Цвета и внешний вид",
                                      "Информация о сборке"};
    ImGui::PushStyleColor(ImGuiCol_Text, c.text_muted);
    ImGui::TextUnformatted(subtitles[static_cast<int>(g.current)]);
    ImGui::PopStyleColor();
    ImGui::Dummy({0.0f, 10.0f});

    const auto width = content_w - 2.0f;
    switch (g.current)
    {
        case page::home: page_home(width); break;
        case page::settings: page_settings(width); break;
        case page::appearance: page_appearance(width); break;
        default: page_about(width); break;
    }
    ImGui::Dummy({0.0f, 8.0f});
    ImGui::EndChild();
    ImGui::PopStyleVar();

    ImGui::End();
    ImGui::PopStyleVar(2);

    if (g.debug)
        draw_debug_overlay(display);
    return actions;
}
}
