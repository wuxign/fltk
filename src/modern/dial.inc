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
    modern::disk(left, top, side);
    const int stroke = side >= 48 ? 5 : 2;
    fl_color(fl_color_average(FL_FOREGROUND_COLOR, bg, 0.18f));
    modern::stroke_arc(left, top, side, start, end, stroke, true);
    if (fraction > 0) {
      fl_color(accent);
      modern::stroke_arc(left, top, side, start, position, stroke, fraction == 1);
    }
    if (type() != FL_FILL_DIAL) {
      const double radians = position * M_PI / 180;
      const int dx = int(cos(radians) * side * 0.32);
      const int dy = int(sin(radians) * side * 0.32);
      fl_color(accent);
      if (type() == FL_LINE_DIAL) {
        modern::stroke_line({double(cx), double(cy)}, {double(cx + dx), double(cy - dy)}, 3);
      } else {
        modern::disk(cx + dx - 4, cy - dy - 4, 8);
      }
    }
