// This file is distributed under the terms in the FLTK COPYING file.

    const bool active = active_r();
    const bool focused = active && modern::focused(*this);
    const bool hovered = active && Fl::belowmouse() == this;
    const Fl_Color accent = selection_color();
    const Fl_Color fill = !active ? fl_inactive(color()) : hovered ? modern::mix(color(), accent, 0.05f) : color();
    modern::surface(x(), y(), w(), h(), fill,
                    focused ? fl_contrast(accent, fill) : modern::outline(fill), modern::field_radius);
    if (w() > 32 && h() > 14) {
      const bool compact = w() < modern::compact_field_width;
      const int arrow = x() + w() - (compact ? 10 : 16);
      const int left = x() + (compact ? modern::compact_choice_padding : modern::field_padding);
      const int text_width = arrow - left - 8;
      modern::chevron(arrow, y() + h() / 2, FL_ORIENT_DOWN,
                      active ? textcolor() : fl_inactive(textcolor()), compact ? 3 : 4);
      if (const Fl_Menu_Item* item = mvalue()) {
        Fl_Menu_Item label = *item;
        label.flags &= ~(FL_MENU_TOGGLE | FL_MENU_RADIO);
        if (!active) label.deactivate();
        fl_push_clip(left, y() + 3, text_width, h() - 6);
        fl_draw_shortcut = 2;
        label.draw(left - 3, y() + 3, text_width + 6, h() - 6, this, 0);
        fl_pop_clip();
      }
    }
    draw_label();
