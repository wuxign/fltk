// This file is distributed under the terms in the FLTK COPYING file.

namespace {
int directory_height(const Fl_File_Input& widget) {
  return Fl::is_scheme("modern") && widget.h() >= modern::directory_bar_min_height ? modern::directory_bar_height : 10;
}
} // namespace
