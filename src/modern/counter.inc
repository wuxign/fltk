// This file is distributed under the terms in the FLTK COPYING file.

    draw_box(FL_UP_BOX, FL_BACKGROUND2_COLOR);
    fl_font(textfont(), textsize());
    fl_color(active_r() ? textcolor() : fl_inactive(textcolor()));
    char value_text[128];
    format(value_text);
    fl_draw(value_text, tx, y(), tw, h(), FL_ALIGN_CENTER);
    int left = x();
    for (int i = 0; i < 4; ++i) {
      const int width = ab[i].width;
      if (width > 0) {
        if (mouseobj_ == i + 1 && width > 4 && h() > 4) {
          fl_color(fl_color_average(FL_SELECTION_COLOR, FL_BACKGROUND2_COLOR, 0.15f));
          fl_rounded_rectf(left + 2, y() + 2, width - 4, h() - 4, 5);
        }
        const int cx = left + width / 2, cy = y() + h() / 2;
        const int direction = i < 2 ? -1 : 1;
        fl_color(active_r() ? labelcolor() : fl_inactive(labelcolor()));
        const int arrows = i == 0 || i == 3 ? 2 : 1;
        if (width >= 10 && h() >= 10) for (int a = 0; a < arrows; ++a) {
          const int edge = cx + (a * 6 - (arrows - 1) * 3);
          fl_line(edge - 2 * direction, cy - 4, edge + 2 * direction, cy,
                  edge - 2 * direction, cy + 4);
        }
        left += width;
      }
      if (i == 1) left += tw;
    }
    if (Fl::focus() == this) draw_focus(FL_UP_BOX, x(), y(), w(), h(), FL_BACKGROUND2_COLOR);
