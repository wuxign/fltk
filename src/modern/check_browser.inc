// This file is distributed under the terms in the FLTK COPYING file.

    const int side = CHECK_SIZE + 2;
    const int left = X + 6, top = Y + (item_height(v) - side) / 2;
    Fl_Color accent = FL_SELECTION_COLOR;
    if (!active_r()) accent = fl_inactive(accent);
    fl_color(i->checked ? accent : FL_BACKGROUND2_COLOR);
    fl_rounded_rectf(left, top, side, side, 3);
    if (i->checked) {
      modern::check(left, top, side, fl_contrast(FL_WHITE, accent));
    } else {
      fl_color(fl_color_average(col, FL_BACKGROUND2_COLOR, 0.50f));
      fl_rounded_rect(left, top, side, side, 3);
    }
    fl_font(textfont(), tsize);
    fl_color(i->selected ? fl_contrast(col, selection_color()) : col);
    fl_draw(s, left + side + 8, Y + (item_height(v) - fl_height()) / 2 + fl_height() - fl_descent());
