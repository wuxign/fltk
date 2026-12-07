// This file is distributed under the terms in the FLTK COPYING file.

namespace {
bool padded_field(const Fl_Input& widget) {
  return widget.w() > 28 && Fl::is_scheme("modern") &&
         (modern::standard_box(widget.box()) || modern::integrated_input(widget));
}

int field_dx(const Fl_Input& widget) {
  if (!padded_field(widget)) return Fl::box_dx(widget.box());
  return widget.w() < modern::compact_field_width ? modern::compact_input_padding : modern::field_padding;
}
int field_dw(const Fl_Input& widget) {
  return padded_field(widget) ? 2 * field_dx(widget) : Fl::box_dw(widget.box());
}
} // namespace
