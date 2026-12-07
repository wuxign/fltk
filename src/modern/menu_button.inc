// This file is distributed under the terms in the FLTK COPYING file.

    const Fl_Color color_value = active_r() ? color() : fl_inactive(color());
    const Fl_Color surface = pressed_menu_button_ == this
                              ? modern::mix(color_value, labelcolor(), 0.075f) : color_value;
    modern::surface(x(), y(), w(), h(), surface, modern::outline(surface), modern::field_radius);
    draw_label(x() + modern::field_padding, y(), w() - 32 - modern::field_padding, h());
    modern::chevron(x() + w() - 16, y() + h() / 2, FL_ORIENT_DOWN,
                    active_r() ? labelcolor() : fl_inactive(labelcolor()));
    if (modern::focused(*this)) modern::focus(x(), y(), w(), h(), surface, modern::field_radius);
