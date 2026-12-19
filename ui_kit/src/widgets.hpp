#pragma once
#include "theme.hpp"

#include <span>

namespace ui
{
// Sidebar navigation button with icon index (0..3).
bool nav_button(const char* label, bool active, int icon);
// Pill-shaped tab button.
bool tab_button(const char* label, bool active);

// Card: rounded translucent panel with a section title. Rows go between begin/end.
void begin_card(const char* id, const char* title, float width);
void end_card();

// Rows: label on the left, control aligned to the right.
bool toggle_row(const char* label, bool& value);
bool slider_row(const char* label, float& value, float min, float max, const char* format = "%.0f");
bool slider_row(const char* label, int& value, int min, int max, const char* suffix = "");
bool select_row(const char* label, int& value, std::span<const char* const> options);
bool color_row(const char* label, ImVec4& color);
bool accent_button(const char* label, ImVec2 size = {0.0f, 36.0f});

void section_title(const char* text);
}
