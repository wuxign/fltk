// This file is distributed under the terms in the FLTK COPYING file.

    const Fl_Color face = active_r() ? col : fl_inactive(col);
    if (box() == FL_FLAT_BOX)
      modern::fill(x(), y(), w(), h(), face, modern::field_radius);
    else
      modern::surface(x(), y(), w(), h(), face, modern::outline(face), modern::field_radius);
    draw_backdrop();
    if (labeltype() == FL_NORMAL_LABEL) {
      const Fl_Color original = labelcolor();
      labelcolor(fl_contrast(original, face));
      draw_label();
      labelcolor(original);
    } else {
      draw_label();
    }
    if (modern::focused(*this)) modern::focus(x(), y(), w(), h(), face, modern::field_radius);
