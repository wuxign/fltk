// This file is distributed under the terms in the FLTK COPYING file.

#ifndef FLTK_MODERN_DESIGN_H
#define FLTK_MODERN_DESIGN_H

#include <FL/Fl.H>
#include <FL/Fl_Widget.H>
#include <FL/fl_draw.H>
#include "raster.H"

class Fl_Slider;

class Fl_Button;

namespace modern {

constexpr int field_radius = 9;
constexpr int panel_radius = 12;
constexpr int indicator_radius = 5;
constexpr int field_padding = 11;
constexpr int compact_field_width = 76;
constexpr int compact_input_padding = 5;
constexpr int compact_choice_padding = 6;
constexpr int directory_bar_min_height = 40;
constexpr int directory_bar_height = 20;
constexpr int directory_font_size = 12;
constexpr int directory_item_padding = 14;
constexpr int check_browser_row_spacing = 12;
constexpr int check_browser_extra_width = 16;
constexpr int scrollbar_width = 15;
constexpr int popup_padding = 6;
constexpr int popup_gap = 5;
constexpr int popup_row_spacing = 17;
constexpr int popup_extra_width = 54;
constexpr int selection_radius = 6;

Fl_Color mix(Fl_Color base, Fl_Color tint, float amount);
Fl_Color accent();
Fl_Color outline(Fl_Color background, float amount = 0.19f);
void fill(int x, int y, int w, int h, Fl_Color color, int radius);
void surface(int x, int y, int w, int h, Fl_Color color, Fl_Color edge, int radius);
void focus(int x, int y, int w, int h, Fl_Color background, int radius);
bool focused(const Fl_Widget& widget);
bool standard_box(Fl_Boxtype box);
bool value_slider_frame(const Fl_Slider& slider);
void chevron(int x, int y, Fl_Orientation direction, Fl_Color color, int size = 4);
void check(int x, int y, int side, Fl_Color color);
void stroke_path(const raster::Point* points, std::size_t count, int width);
void stroke_line(raster::Point from, raster::Point to, int width);
void disk(int x, int y, int diameter);
void ring(int x, int y, int diameter);
void stroke_arc(int x, int y, int diameter, double from, double to, int width, bool cacheable);
void draw_browser_selection(int x, int y, int w, int h);
void draw_box_focus(int x, int y, int w, int h, Fl_Color fg, Fl_Color bg);
void draw_hue_marker(int x, int y);
void draw_value_marker(int x, int y, int w);
Fl_Color button_color(const Fl_Button& button);
void install_boxes();

} // namespace modern
#endif
