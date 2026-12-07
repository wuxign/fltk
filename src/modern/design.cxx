// This file is distributed under the terms in the FLTK COPYING file.

#include "design.H"
#include <algorithm>

namespace modern {

Fl_Color mix(Fl_Color base, Fl_Color tint, float amount) {
  return fl_color_average(tint, base, amount);
}

Fl_Color accent() { return FL_SELECTION_COLOR; }

Fl_Color outline(Fl_Color background, float amount) {
  return mix(background, fl_contrast(FL_FOREGROUND_COLOR, background), amount);
}

void fill(int x, int y, int w, int h, Fl_Color color, int radius) {
  if (w <= 0 || h <= 0) return;
  fl_color(color);
  fl_rounded_rectf(x, y, w, h, (std::min)(radius, (std::min)(w, h) / 2));
}

void surface(int x, int y, int w, int h, Fl_Color color, Fl_Color edge, int radius) {
  fill(x, y, w, h, edge, radius);
  fill(x + 1, y + 1, w - 2, h - 2, color, radius > 0 ? radius - 1 : 0);
}

void focus(int x, int y, int w, int h, Fl_Color background, int radius) {
  if (w < 10 || h < 10) return;
  const Fl_Color previous = fl_color();
  fl_color(fl_contrast(accent(), background));
  fl_rounded_rect(x + 1, y + 1, w - 2, h - 2, radius > 0 ? radius - 1 : 0);
  fl_color(previous);
}

bool focused(const Fl_Widget& widget) {
  return Fl::visible_focus() && widget.visible_focus() && Fl::focus() == &widget;
}

bool standard_box(Fl_Boxtype box) {
  return box == FL_UP_BOX || box == FL_DOWN_BOX || box == FL_THIN_UP_BOX || box == FL_THIN_DOWN_BOX;
}

void chevron(int x, int y, Fl_Orientation direction, Fl_Color color, int size) {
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

void check(int x, int y, int side, Fl_Color color) {
  if (side < 8) return;
  fl_color(color);
  const int inset = side > 14 ? 4 : 2;
  fl_line_style(FL_SOLID | FL_CAP_ROUND | FL_JOIN_ROUND, 2);
  fl_line(x + inset, y + side / 2, x + side / 2 - 1, y + side - inset - 1,
          x + side - inset, y + inset);
  fl_line_style(0);
}

void draw_browser_selection(int x, int y, int w, int h) {
  fl_rounded_rectf(x + 2, y + 1, w - 4, h - 2, 4);
}

void draw_box_focus(int x, int y, int w, int h, Fl_Color fg, Fl_Color bg) {
  if (w > 4 && h > 4) {
    const Fl_Color old = fl_color();
    fl_color(fl_color_average(fl_contrast(fg, bg), bg, 0.70f));
    const int radius = (std::min)(4, (std::min)(w - 4, h - 4) / 2);
    fl_rounded_rect(x + 2, y + 2, w - 4, h - 4, radius);
    fl_color(old);
  }
}

void draw_hue_marker(int x, int y) {
  const int left = x - 3, top = y - 3;
  fl_color(FL_BLACK);
  fl_arc(left, top, 12, 12, 0, 360);
  fl_color(FL_WHITE);
  fl_arc(left + 1, top + 1, 10, 10, 0, 360);
}

void draw_value_marker(int x, int y, int w) {
  fl_color(FL_BLACK);
  fl_rounded_rectf(x, y, w, 6, 3);
  fl_color(FL_WHITE);
  fl_rounded_rectf(x + 1, y + 1, w - 2, 4, 2);
}

} // namespace modern
