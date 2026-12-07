// This file is distributed under the terms in the FLTK COPYING file.

      const Fl_Color face = FL_BACKGROUND2_COLOR;
      const Fl_Color ink = fl_contrast(check_color, face);
      const int left = x + 2, top = y + d;
      if (flags & FL_MENU_RADIO) {
        fl_color(modern::outline(face, 0.45f));
        modern::disk(left, top, W);
        fl_color(face);
        modern::disk(left + 1, top + 1, W - 2);
        if (value()) {
          const int dot = W / 2;
          fl_color(ink);
          modern::disk(left + (W - dot) / 2, top + (W - dot) / 2, dot);
        }
      } else {
        modern::surface(left, top, W, W, face, modern::outline(face, 0.45f), modern::indicator_radius);
        if (value()) modern::check(left, top, W, ink);
      }
