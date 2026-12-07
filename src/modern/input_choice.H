// This file is distributed under the terms in the FLTK COPYING file.

#ifndef FLTK_MODERN_INPUT_CHOICE_H
#define FLTK_MODERN_INPUT_CHOICE_H

#include "design.H"
#include <FL/Fl_Input_Choice.H>

namespace modern {

inline bool integrated_choice(Fl_Input_Choice& choice) {
  return Fl::is_scheme("modern") && standard_box(choice.box()) &&
         choice.input()->parent() == &choice && choice.menubutton()->parent() == &choice &&
         choice.input()->box() == FL_FLAT_BOX &&
         standard_box(choice.menubutton()->box()) && choice.w() > 36 && choice.h() > 16;
}

inline bool integrated_input(const Fl_Input& input) {
  if (input.box() != FL_FLAT_BOX || !Fl::is_scheme("modern")) return false;
  auto* choice = dynamic_cast<Fl_Input_Choice*>(input.parent());
  return choice && choice->input() == &input && integrated_choice(*choice);
}

} // namespace modern
#endif
