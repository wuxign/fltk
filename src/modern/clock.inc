// This file is distributed under the terms in the FLTK COPYING file.

    const int diameter = (std::min)(W, H) - 4;
    const int left = X + (W - diameter) / 2, top = Y + (H - diameter) / 2;
    const int cx = left + diameter / 2, cy = top + diameter / 2;
    const Fl_Color face = active_r() ? FL_BACKGROUND2_COLOR : fl_inactive(FL_BACKGROUND2_COLOR);
    const int radius = type() == FL_ROUND_CLOCK ? diameter / 2 : modern::panel_radius;
    modern::surface(left, top, diameter, diameter, face, modern::outline(face), radius);
    static constexpr double circle = 6.283185307179586;
    const auto hand = [cx, cy, diameter](double portion, double length, int width, Fl_Color color) {
      const double angle = portion * circle;
      fl_color(color);
      fl_line_style(FL_SOLID | FL_CAP_ROUND, width);
      fl_line(cx, cy, cx + int(std::sin(angle) * diameter * length),
                      cy - int(std::cos(angle) * diameter * length));
      fl_line_style(0);
    };
    fl_color(modern::outline(face, 0.46f));
    for (int i = 0; i < 12; ++i) {
      const double angle = i * circle / 12;
      const int dot = i % 3 == 0 ? 4 : 2;
      fl_pie(cx + int(std::sin(angle) * diameter * 0.40) - dot / 2,
             cy - int(std::cos(angle) * diameter * 0.40) - dot / 2, dot, dot, 0, 360);
    }
    const Fl_Color ink = active_r() ? FL_FOREGROUND_COLOR : fl_inactive(FL_FOREGROUND_COLOR);
    hand((hour() + minute() / 60.0) / 12, 0.23, 4, ink);
    hand((minute() + second() / 60.0) / 60, 0.34, 3, ink);
    hand(second() / 60.0, 0.36, 1, modern::accent());
    fl_color(modern::accent());
    fl_pie(cx - 3, cy - 3, 6, 6, 0, 360);
