// This file is distributed under the terms in the FLTK COPYING file.

    const Fl_Color fill = active_r() ? FL_BACKGROUND2_COLOR : fl_inactive(FL_BACKGROUND2_COLOR);
    const char* speeds[]{"100x", "10x", "1x"};
    for (int i = 0; i < 3; ++i) {
      const int left = x() + dx * i, top = y() + dy * (2 - i);
      const Fl_Color face = drag == i + 1 ? modern::mix(fill, modern::accent(), 0.16f) : fill;
      modern::surface(left + 2, top, W - 4, H, face, modern::outline(face), modern::field_radius);
      fl_color(fl_contrast(FL_FOREGROUND_COLOR, face));
      fl_font(labelfont(), labelsize());
      fl_draw(speeds[i], left, top, W, H, FL_ALIGN_CENTER);
    }
    if (modern::focused(*this)) modern::focus(x(), y(), w(), h(), fill, modern::field_radius);
