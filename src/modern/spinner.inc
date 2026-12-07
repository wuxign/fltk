// This file is distributed under the terms in the FLTK COPYING file.

    const Fl_Color face = active_r() ? input_.color() : fl_inactive(input_.color());
    const Fl_Color edge = modern::outline(face);
    modern::surface(x(), y(), w(), h(), face, edge, modern::field_radius);
    const int column = up_button_.x();
    fl_push_clip(x() + 3, y() + 3, column - x() - 6, h() - 6);
    const Fl_Boxtype original = input_.box();
    input_.box(FL_UP_BOX);
    draw_child(input_);
    input_.box(original);
    fl_pop_clip();
    for (Fl_Button* step : {&up_button_, &down_button_}) {
      const Fl_Color icon = active_r() ? labelcolor() : fl_inactive(labelcolor());
      if (active_r() && (step->value() || Fl::belowmouse() == step)) {
        modern::fill(step->x() + 2, step->y() + 2, step->w() - 4, step->h() - 4,
                     modern::mix(face, modern::accent(), step->value() ? 0.16f : 0.07f), 5);
      }
      modern::chevron(step->x() + step->w() / 2, step->y() + step->h() / 2,
                      step == &up_button_ ? FL_ORIENT_UP : FL_ORIENT_DOWN, icon);
    }
    fl_color(edge);
    fl_yxline(column, y() + 4, y() + h() - 5);
    fl_xyline(column + 4, down_button_.y(), x() + w() - 5);
    if (modern::focused(input_) || modern::focused(up_button_) || modern::focused(down_button_))
      modern::focus(x(), y(), w(), h(), face, modern::field_radius);
    draw_label();
