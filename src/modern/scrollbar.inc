// This file is distributed under the terms in the FLTK COPYING file.

    const bool hor = horizontal();
    const int span = hor ? w() : h(), cross = hor ? h() : w();
    if (span <= 0 || cross <= 0) return;
    const Fl_Color bg = color() != FL_DARK2 ? color() :
                        parent() && !parent()->as_window() ? parent()->color() : FL_BACKGROUND2_COLOR;
    const bool active = active_r() && (Fl::pushed() == this || Fl::belowmouse() == this);
    const Fl_Color thumb = fl_color_average(fl_contrast(FL_FOREGROUND_COLOR, bg), bg,
                                            active ? 0.54f : 0.35f);
    const int minimum_size = cross / 2 + 1;
    int extent = int(slider_size() * span + 0.5);
    if (extent < minimum_size) extent = minimum_size;
    if (extent > span) extent = span;
    const double range = maximum() - minimum();
    const double value_fraction = range == 0 ? 0.5 : (value() - minimum()) / range;
    const int travel = span - extent;
    const int position = value_fraction <= 0 ? 0 : value_fraction >= 1 ? travel :
                         int(value_fraction * travel + 0.5);
    const int thickness = cross > 10 ? (active ? 8 : 6) : cross;
    const int offset = (cross - thickness) / 2;
    fl_color(bg);
    fl_rectf(x(), y(), w(), h());
    fl_color(thumb);
    fl_rounded_rectf(x() + (hor ? position : offset), y() + (hor ? offset : position),
                     hor ? extent : thickness, hor ? thickness : extent,
                     (extent < thickness ? extent : thickness) / 2);
