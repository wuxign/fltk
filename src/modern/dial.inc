// This file is distributed under the terms in the FLTK COPYING file.

    const int side = (W < H ? W : H) - 8;
    const int left = X + (W - side) / 2, top = Y + (H - side) / 2;
    const int cx = left + side / 2, cy = top + side / 2;
    const double ratio = maximum() == minimum() ? 0.0 : (value() - minimum()) / (maximum() - minimum());
    const double fraction = ratio < 0 ? 0 : ratio > 1 ? 1 : ratio;
    const double start = 270 - a1, end = 270 - a2;
    const double position = start + (end - start) * fraction;
    const Fl_Color bg = FL_BACKGROUND2_COLOR;
    Fl_Color accent = selection_color() == FL_INACTIVE_COLOR ? FL_SELECTION_COLOR : selection_color();
    if (!active_r()) accent = fl_inactive(accent);
    fl_color(bg);
    fl_pie(left, top, side, side, 0, 360);
    fl_line_style(FL_SOLID | FL_CAP_ROUND, side >= 48 ? 5 : 2);
    fl_color(fl_color_average(FL_FOREGROUND_COLOR, bg, 0.18f));
    fl_arc(left, top, side, side, end < start ? end : start, end < start ? start : end);
    if (fraction > 0) {
      fl_color(accent);
      fl_arc(left, top, side, side, position < start ? position : start,
             position < start ? start : position);
    }
    fl_line_style(0);
    if (type() != FL_FILL_DIAL) {
      const double radians = position * M_PI / 180;
      const int dx = int(cos(radians) * side * 0.32);
      const int dy = int(sin(radians) * side * 0.32);
      fl_color(accent);
      if (type() == FL_LINE_DIAL) {
        fl_line_style(FL_SOLID | FL_CAP_ROUND, 3);
        fl_line(cx, cy, cx + dx, cy - dy);
        fl_line_style(0);
      } else {
        fl_pie(cx + dx - 4, cy - dy - 4, 8, 8, 0, 360);
      }
    }
