// This file is distributed under the terms in the FLTK COPYING file.

    const bool hor = horizontal();
    const int span = hor ? w() : h();
    const int perpendicular = hor ? h() : w();
    const Fl_Color face = active_r() ? FL_BACKGROUND2_COLOR : fl_inactive(FL_BACKGROUND2_COLOR);
    modern::surface(x(), y(), w(), h(), face, modern::outline(face), modern::field_radius);
    const int phase = step() ? static_cast<int>(std::fmod(value() / step(), 5.0) + 5.0) % 5 : 0;
    const int middle = perpendicular / 2;
    for (int p = 10 + phase; p < span - 8; p += 5) {
      const int extent = p % 10 < 5 ? 6 : 4;
      fl_color(modern::outline(face, 0.33f));
      if (hor) fl_yxline(x() + p, y() + middle - extent, y() + middle + extent);
      else fl_xyline(x() + middle - extent, y() + p, x() + middle + extent);
    }
    if (modern::focused(*this)) modern::focus(x(), y(), w(), h(), face, modern::field_radius);
