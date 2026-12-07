// This file is distributed under the terms in the FLTK COPYING file.

#ifndef FLTK_MODERN_INPUT_CHOICE_H
#define FLTK_MODERN_INPUT_CHOICE_H

#include "design.H"
#include <FL/Fl_Input_Choice.H>
#include <FL/Fl_Spinner.H>

namespace modern {

inline bool integrated_choice(Fl_Input_Choice& choice) {
  return Fl::is_scheme("modern") && standard_box(choice.box()) &&
         choice.input()->parent() == &choice && choice.menubutton()->parent() == &choice &&
         choice.input()->box() == FL_FLAT_BOX &&
         standard_box(choice.menubutton()->box()) && choice.w() > 36 && choice.h() > 16;
}

inline bool integrated_input(const Fl_Input& input) {
  if (!Fl::is_scheme("modern")) return false;
  if (input.box() == FL_FLAT_BOX) {
    auto* choice = dynamic_cast<Fl_Input_Choice*>(input.parent());
    return choice && choice->input() == &input && integrated_choice(*choice);
  }
  if (!standard_box(input.box())) return false;
  auto* spinner = dynamic_cast<Fl_Spinner*>(input.parent());
  return spinner && spinner->w() > 40 && spinner->h() > 20 && spinner->child(0) == &input;
}

} // namespace modern
#endif
