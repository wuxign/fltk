// This file is distributed under the terms in the FLTK COPYING file.

    if ((x2 < x1 + W) && what == RIGHT) x1 = x2 - W;
    const int height = H < 0 ? -H : H;
    const int top = H < 0 ? y() + h() - height : y();
    const Fl_Color accent = FL_SELECTION_COLOR;
    if ((sel || o == push_) && W > 4 && height > 4) {
      fl_color(fl_color_average(accent, FL_BACKGROUND2_COLOR, sel ? 0.14f : 0.08f));
      fl_rounded_rectf(x1 + 2, top + 2, W - 4, height - 4, 6);
    }
    if ((o->when() & FL_WHEN_CLOSED) && !(flags & 1)) {
      const int size = labelsize() / 2;
      fl_draw_symbol("@3+", x1 + EXTRASPACE/2, top + (height - size)/2, size, size, oc);
      wc = size + EXTRAGAP;
    }
    if (sel) o->labelcolor(fl_contrast(accent, FL_BACKGROUND2_COLOR));
    o->draw_label(x1 + wc, top, W - wc, height, tab_align());
    if (sel && Fl::focus() == this) draw_focus(FL_UP_BOX, x1, top, W, height);
    o->labelcolor(oc);
    o->labeltype(ot);
    fl_draw_shortcut = prev_draw_shortcut;
