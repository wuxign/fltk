// This file is distributed under the terms in the FLTK COPYING file.

#include "design.H"
#include <FL/Fl_Graphics_Driver.H>
#include <FL/Fl_Value_Slider.H>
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

bool value_slider_frame(const Fl_Slider& slider) {
  return standard_box(slider.box()) && dynamic_cast<const Fl_Value_Slider*>(&slider);
}

void chevron(int x, int y, Fl_Orientation direction, Fl_Color color, int size) {
  const int tip = (size + 1) / 2;
  const int width = size <= 2 ? 1 : 2;
  fl_color(color);
  const double cx = x, cy = y;
  if (direction == FL_ORIENT_LEFT || direction == FL_ORIENT_RIGHT) {
    const int d = direction == FL_ORIENT_LEFT ? -tip : tip;
    const raster::Point points[] = {{cx - d, cy - size}, {cx + d, cy}, {cx - d, cy + size}};
    stroke_path(points, 3, width);
  } else {
    const int d = direction == FL_ORIENT_UP ? -tip : tip;
    const raster::Point points[] = {{cx - size, cy - d}, {cx, cy + d}, {cx + size, cy - d}};
    stroke_path(points, 3, width);
  }
}

void check(int x, int y, int side, Fl_Color color) {
  if (side < 8) return;
  fl_color(color);
  const int inset = side > 14 ? 4 : 2;
  const double left = x, top = y;
  const raster::Point points[] = {{left + inset, top + side / 2},
                                  {left + side / 2 - 1, top + side - inset - 1},
                                  {left + side - inset, top + inset}};
  stroke_path(points, 3, side < 12 ? 1 : 2);
}

void stroke_path(const raster::Point* points, std::size_t count, int width) {
  if (raster::polyline(*fl_graphics_driver, points, count, width)) return;
  fl_line_style(FL_SOLID | FL_CAP_ROUND | FL_JOIN_ROUND, width);
  if (count == 3)
    fl_line(int(points[0].x), int(points[0].y), int(points[1].x), int(points[1].y),
            int(points[2].x), int(points[2].y));
  else
    for (std::size_t i = 1; i < count; ++i)
      fl_line(int(points[i-1].x), int(points[i-1].y), int(points[i].x), int(points[i].y));
  fl_line_style(0);
}

void stroke_line(raster::Point from, raster::Point to, int width) {
  const raster::Point points[] = {from, to};
  stroke_path(points, 2, width);
}

void disk(int x, int y, int diameter) {
  if (!raster::circle(*fl_graphics_driver, x, y, diameter))
    fl_pie(x, y, diameter, diameter, 0, 360);
}

void ring(int x, int y, int diameter) {
  if (!raster::circle(*fl_graphics_driver, x, y, diameter, 1))
    fl_arc(x, y, diameter, diameter, 0, 360);
}

void stroke_arc(int x, int y, int diameter, double from, double to, int width, bool cacheable) {
  const double first = (std::min)(from, to), last = (std::max)(from, to);
  if (raster::arc(*fl_graphics_driver, x, y, diameter, first, last, width, cacheable)) return;
  fl_line_style(FL_SOLID | FL_CAP_ROUND, width);
  fl_arc(x, y, diameter, diameter, first, last);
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
  ring(left, top, 12);
  fl_color(FL_WHITE);
  ring(left + 1, top + 1, 10);
}

void draw_value_marker(int x, int y, int w) {
  fl_color(FL_BLACK);
  fl_rounded_rectf(x, y, w, 6, 3);
  fl_color(FL_WHITE);
  fl_rounded_rectf(x + 1, y + 1, w - 2, 4, 2);
}

} // namespace modern
