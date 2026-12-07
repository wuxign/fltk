// This file is distributed under the terms in the FLTK COPYING file.

#include "design.H"
#include <algorithm>

namespace {

template<bool Pressed, bool Fill>
void modern_box(int x, int y, int w, int h, Fl_Color color) {
  if (w <= 0 || h <= 0) return;
  const int radius = (std::min)(h >= 32 ? modern::panel_radius : modern::indicator_radius,
                                (std::min)(w, h) / 2);
  const Fl_Color fill = Pressed ? modern::mix(color, FL_FOREGROUND_COLOR, 0.035f) : color;
  const Fl_Color border = modern::outline(fill);
  if (Fill) {
    modern::surface(x, y, w, h, fill, border, radius);
  } else {
    fl_color(border);
    fl_rounded_rect(x, y, w, h, radius);
  }
}

void modern_focus(Fl_Boxtype, int x, int y, int w, int h, Fl_Color, Fl_Color bg) {
  modern::focus(x, y, w, h, bg, h >= 32 ? modern::panel_radius : modern::indicator_radius);
}

} // namespace

void modern::install_boxes() {
  Fl::set_boxtype(FL_UP_BOX, modern_box<false, true>, 3, 3, 6, 6, modern_focus);
  Fl::set_boxtype(FL_DOWN_BOX, modern_box<true, true>, 3, 3, 6, 6, modern_focus);
  Fl::set_boxtype(FL_THIN_UP_BOX, modern_box<false, true>, 1, 1, 2, 2, modern_focus);
  Fl::set_boxtype(FL_THIN_DOWN_BOX, modern_box<true, true>, 1, 1, 2, 2, modern_focus);
  Fl::set_boxtype(FL_UP_FRAME, modern_box<false, false>, 3, 3, 6, 6);
  Fl::set_boxtype(FL_DOWN_FRAME, modern_box<true, false>, 3, 3, 6, 6);
  Fl::set_boxtype(FL_THIN_UP_FRAME, modern_box<false, false>, 1, 1, 2, 2);
  Fl::set_boxtype(FL_THIN_DOWN_FRAME, modern_box<true, false>, 1, 1, 2, 2);
  Fl::scrollbar_size(scrollbar_width);
}
