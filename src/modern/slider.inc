// This file is distributed under the terms in the FLTK COPYING file.

    const bool hor = horizontal();
    const bool filled = type() == FL_HOR_FILL_SLIDER || type() == FL_VERT_FILL_SLIDER;
    const int cross = hor ? H : W;
    const int thickness = cross < 12 ? cross / 2 : 6;
    const int track_x = hor ? X : X + (W - thickness) / 2;
    const int track_y = hor ? Y + (H - thickness) / 2 : Y;
    const Fl_Color bg = color();
    const Fl_Color rail = fl_color_average(FL_FOREGROUND_COLOR, bg, 0.17f);
    Fl_Color accent = selection_color() == FL_FOREGROUND_COLOR ?
                       FL_SELECTION_COLOR : selection_color();
    if (accent == FL_GRAY || accent == FL_BACKGROUND2_COLOR) accent = FL_SELECTION_COLOR;
    if (!active_r()) accent = fl_inactive(accent);

    fl_push_clip(X, Y, W, H);
    if (!modern::value_slider_frame(*this)) {
      fl_color(bg);
      fl_rectf(X, Y, W, H);
    }
    fl_color(rail);
    fl_rounded_rectf(track_x, track_y, hor ? W : thickness, hor ? thickness : H, thickness / 2);

    const int endpoint = filled ? S : xx + S / 2;
    const int length = endpoint < 0 ? 0 : endpoint > ww ? ww : endpoint;
    const int start = filled ? xx : 0;
    if (length > 0) {
      fl_color(accent);
      const int radius = (length < thickness ? length : thickness) / 2;
      fl_rounded_rectf(track_x + (hor ? start : 0), track_y + (hor ? 0 : start),
                       hor ? length : thickness, hor ? thickness : length, radius);
    }
    if (!filled) {
      const int available = S < cross ? S : cross;
      const int diameter = available >= 12 ? (available < 20 ? available - 4 : 16) : available;
      const int cx = hor ? X + length : X + W / 2;
      const int cy = hor ? Y + H / 2 : Y + length;
      const int left = cx - diameter / 2, top = cy - diameter / 2;
      if (available >= 12 && modern::focused(*this)) {
        fl_color(fl_color_average(accent, bg, 0.70f));
        modern::ring(left - 2, top - 2, diameter + 4);
      }
      fl_color(accent);
      modern::disk(left, top, diameter);
      if (Fl::pushed() != this && diameter >= 10) {
        fl_color(FL_BACKGROUND2_COLOR);
        modern::disk(left + 2, top + 2, diameter - 4);
      }
    } else if (Fl::focus() == this) {
      fl_draw_box_focus(FL_UP_BOX, X, Y, W, H, FL_BLACK, bg);
    }
    draw_label(X, Y, W, H);
    fl_pop_clip();
