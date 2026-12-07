// This file is distributed under the terms in the FLTK COPYING file.

    const bool focused = h() >= 24 && Fl::visible_focus() && visible_focus() && Fl::focus() == this;
    const bool pressed = Fl::pushed() == this;
    const bool toggle = !down_box();
    const int size = h() >= 28 ? 20 : 15;
    const int width = toggle ? size * 2 : size;
    const int left = x() + 4, top = y() + (h() - size) / 2;
    const int radius = check ? modern::indicator_radius : size / 2;
    const Fl_Color accent = selection_color() == FL_YELLOW ? FL_SELECTION_COLOR : selection_color();
    const Fl_Color surface = FL_BACKGROUND2_COLOR;
    const Fl_Color border = modern::outline(surface, 0.45f);
    const Fl_Color off = toggle ? fl_color_average(FL_FOREGROUND_COLOR, surface, 0.27f) : surface;
    Fl_Color fill = value() ? accent : off;
    if (pressed) fill = fl_color_average(fill, FL_FOREGROUND_COLOR, 0.87f);
    if (!active_r()) fill = fl_inactive(fill);
    if (focused) {
      modern::focus(left - 3, top - 3, width + 6, size + 6, surface, radius + 3);
    }
    fl_color(fill);
    fl_rounded_rectf(left, top, width, size, radius);
    if (!value() && !toggle) {
      fl_color(active_r() ? border : fl_inactive(border));
      fl_rounded_rect(left, top, width, size, radius);
    }
    if (toggle) {
      const int thumb = size - 6;
      fl_color(active_r() && value() ? fl_contrast(FL_WHITE, fill) : FL_WHITE);
      fl_pie(left + (value() ? width - thumb - 3 : 3), top + 3, thumb, thumb, 0, 360);
    } else if (value()) {
      const Fl_Color mark = fl_contrast(FL_WHITE, fill);
      fl_color(active_r() ? mark : fl_color_average(mark, fill, 0.56f));
      if (round) {
        const int dot = size / 2 - 1;
        fl_pie(left + (size - dot) / 2, top + (size - dot) / 2, dot, dot, 0, 360);
      } else {
        modern::check(left, top, size, fl_color());
      }
    }
    const int text_x = left + width + 9;
    draw_label(text_x, y(), x() + w() - text_x, h());
