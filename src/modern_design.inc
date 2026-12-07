// This file is distributed under the terms in the FLTK COPYING file.

#ifndef MODERN_DESIGN_INC
#define MODERN_DESIGN_INC

#include <FL/Fl.H>
#include <FL/Fl_Widget.H>
#include <FL/fl_draw.H>
#include <algorithm>

namespace modern {

constexpr int field_radius = 9;
constexpr int panel_radius = 12;
constexpr int indicator_radius = 5;
constexpr int field_padding = 11;

inline Fl_Color mix(Fl_Color base, Fl_Color tint, float amount) {
  return fl_color_average(tint, base, amount);
}

inline Fl_Color accent() { return FL_SELECTION_COLOR; }

inline Fl_Color outline(Fl_Color background, float amount = 0.19f) {
  return mix(background, fl_contrast(FL_FOREGROUND_COLOR, background), amount);
}

inline void fill(int x, int y, int w, int h, Fl_Color color, int radius) {
  if (w <= 0 || h <= 0) return;
  fl_color(color);
  fl_rounded_rectf(x, y, w, h, (std::min)(radius, (std::min)(w, h) / 2));
}

inline void surface(int x, int y, int w, int h, Fl_Color color, Fl_Color edge, int radius) {
  fill(x, y, w, h, edge, radius);
  fill(x + 1, y + 1, w - 2, h - 2, color, radius > 0 ? radius - 1 : 0);
}

inline void focus(int x, int y, int w, int h, Fl_Color background, int radius) {
  if (w < 10 || h < 10) return;
  const Fl_Color previous = fl_color();
  fl_color(fl_contrast(accent(), background));
  fl_rounded_rect(x + 1, y + 1, w - 2, h - 2, radius > 0 ? radius - 1 : 0);
  fl_color(previous);
}

inline bool focused(const Fl_Widget& widget) {
  return Fl::visible_focus() && widget.visible_focus() && Fl::focus() == &widget;
}

inline bool standard_box(Fl_Boxtype box) {
  return box == FL_UP_BOX || box == FL_DOWN_BOX || box == FL_THIN_UP_BOX || box == FL_THIN_DOWN_BOX;
}

inline void chevron(int x, int y, Fl_Orientation direction, Fl_Color color, int size = 4) {
  const int tip = (size + 1) / 2;
  fl_color(color);
  fl_line_style(FL_SOLID | FL_CAP_ROUND | FL_JOIN_ROUND, 2);
  if (direction == FL_ORIENT_LEFT || direction == FL_ORIENT_RIGHT) {
    const int d = direction == FL_ORIENT_LEFT ? -tip : tip;
    fl_line(x - d, y - size, x + d, y, x - d, y + size);
  } else {
    const int d = direction == FL_ORIENT_UP ? -tip : tip;
    fl_line(x - size, y - d, x, y + d, x + size, y - d);
  }
  fl_line_style(0);
}

inline void check(int x, int y, int side, Fl_Color color) {
  if (side < 8) return;
  fl_color(color);
  const int inset = side > 14 ? 4 : 2;
  fl_line_style(FL_SOLID | FL_CAP_ROUND | FL_JOIN_ROUND, 2);
  fl_line(x + inset, y + side / 2, x + side / 2 - 1, y + side - inset - 1,
          x + side - inset, y + inset);
  fl_line_style(0);
}

} // namespace modern
#endif
