// This file is distributed under the terms in the FLTK COPYING file.

namespace {
bool modern_directory_bar(const Fl_File_Input& widget) {
  return Fl::is_scheme("modern") && widget.h() >= 32;
}

int directory_height(const Fl_File_Input& widget) {
  if (!modern_directory_bar(widget)) return 10;
  return widget.h() >= modern::directory_bar_min_height ? modern::directory_bar_height : 14;
}

int directory_font_size(const Fl_File_Input& widget) {
  const int limit = directory_height(widget) == modern::directory_bar_height ? modern::directory_font_size : 11;
  return widget.textsize() > limit ? limit : widget.textsize();
}
} // namespace
