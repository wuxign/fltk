// This file is distributed under the terms in the FLTK COPYING file.

#include "design.H"
#include <FL/Fl_Button.H>

namespace modern {

Fl_Color button_color(const Fl_Button& button) {
  const Fl_Color base = button.color();
  if (!button.value()) {
    return button.active_r() && button.box() && Fl::belowmouse() == &button
        ? modern::mix(base, FL_FOREGROUND_COLOR, 0.035f) : base;
  }
  const bool momentary = button.type() != FL_TOGGLE_BUTTON && button.type() != FL_RADIO_BUTTON;
  if (momentary) return modern::mix(base, FL_FOREGROUND_COLOR, 0.085f);
  return modern::mix(base, button.selection_color(), Fl::pushed() == &button ? 0.24f : 0.16f);
}

} // namespace modern
