// This file is distributed under the terms in the FLTK COPYING file.

    const int mid = y() + h() / 2 + 2;
    const int left = x() + w() - dx - W / 2 - 7;
    fl_color(active_r() ? labelcolor() : fl_inactive(labelcolor()));
    if (W >= 16 && h() >= 16) {
      fl_line_style(FL_SOLID | FL_CAP_ROUND | FL_JOIN_ROUND, 2);
      fl_line(left + 13, mid - 7, left + 13, mid, left, mid);
      fl_line(left + 4, mid - 4, left, mid, left + 4, mid + 4);
      fl_line_style(0);
    }
