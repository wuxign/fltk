// This file is distributed under the terms in the FLTK COPYING file.

    const double ratio = maximum_ > minimum_ ? (value_ - minimum_) / (maximum_ - minimum_) : 0;
    const int fill = ratio <= 0 ? 0 : ratio >= 1 ? w() : int(w() * ratio + 0.5);
    const int radius = h() < 14 ? h() / 2 : 7;
    const Fl_Color bg = fl_color_average(FL_FOREGROUND_COLOR, color(), 0.12f);
    Fl_Color accent = selection_color() == FL_YELLOW ? FL_SELECTION_COLOR : selection_color();
    if (!active_r()) accent = fl_inactive(accent);
    fl_color(bg);
    fl_rounded_rectf(x(), y(), w(), h(), radius);
    if (fill) {
      fl_color(accent);
      if (fill == 1) fl_rectf(x(), y(), fill, h());
      else fl_rounded_rectf(x(), y(), fill, h(), fill < 2 * radius ? fill / 2 : radius);
    }
    const Fl_Color original = labelcolor();
    fl_push_clip(x(), y(), fill, h());
    labelcolor(fl_contrast(original, accent));
    draw_label();
    fl_pop_clip();
    fl_push_clip(x() + fill, y(), w() - fill, h());
    labelcolor(original);
    draw_label();
    fl_pop_clip();
