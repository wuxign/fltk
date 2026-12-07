// This file is distributed under the terms in the FLTK COPYING file.

    const Fl_Color fill = inp_->active_r() ? inp_->color() : fl_inactive(inp_->color());
    const bool focused = modern::focused(*inp_) || modern::focused(*menu_);
    modern::surface(x(), y(), w(), h(), fill,
                    focused ? fl_contrast(menu_->selection_color(), fill) : modern::outline(fill),
                    modern::field_radius);
    draw_child(*inp_);
    draw_child(*menu_);
    draw_label();
