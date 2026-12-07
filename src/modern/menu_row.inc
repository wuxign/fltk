// This file is distributed under the terms in the FLTK COPYING file.

    xx = modern::popup_padding + 7;
    ww = w() - xx - modern::popup_padding - 24;
    yy = modern::popup_padding + n * itemheight;
    hh = itemheight;
    const Fl_Color surface = popup_surface();
    Fl_Color row_background = surface;
    if (n == selected) {
      row_background = modern::mix(surface, button->selection_color(), 0.15f);
      modern::fill(modern::popup_padding, yy + 1, w() - 2 * modern::popup_padding, hh - 2, row_background, modern::selection_radius);
    }
    Fl_Menu_Item item = *m;
    const Fl_Color text = item.labelcolor_ ? Fl_Color(item.labelcolor_) : button->textcolor();
    item.labelcolor(fl_contrast(text, row_background));
    item.draw(xx, yy, ww, hh, button, 0);
    if (m == button->mvalue() && !m->submenu() && !m->shortcut_) {
      const Fl_Color check = fl_contrast(button->selection_color(), row_background);
      modern::check(w() - 24, yy + (hh - 12) / 2, 12, check);
    }
