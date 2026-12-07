// This file is distributed under the terms in the FLTK COPYING file.

    const Fl_Color fill = active_r() ? color() : fl_inactive(color());
    const bool focus = modern::focused(*this);
    modern::surface(x(), y(), w(), h(), fill,
                    focus ? fl_contrast(modern::accent(), fill) : modern::outline(fill),
                    modern::field_radius);
    clear_damage(damage() | FL_DAMAGE_ALL);
