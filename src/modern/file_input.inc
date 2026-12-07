// This file is distributed under the terms in the FLTK COPYING file.

    const int height = directory_height(*this);
    const Fl_Color face = modern::mix(color(), FL_FOREGROUND_COLOR, 0.065f);
    modern::fill(x(), y(), w(), height, face, 7);
    fl_push_clip(x(), y(), w(), height);
    const char* part = value();
    int position = x() - xscroll();
    fl_font(textfont(), textsize() > modern::directory_font_size ? modern::directory_font_size : textsize());
    for (int index = 0; buttons_[index]; ++index) {
      const char* end = Fl::system_driver()->next_dir_sep(part);
      if (!end) break;
      const int width = buttons_[index];
      if (pressed_ == index)
        modern::fill(position + 1, y() + 1, width - 2, height - 2,
                     modern::mix(face, modern::accent(), 0.16f), 5);
      fl_color(fl_contrast(textcolor(), face));
      const int length = end == part ? 1 : static_cast<int>(end - part);
      fl_draw(part, length, position + 5, y() + (height - fl_height()) / 2 + fl_height() - fl_descent());
      modern::chevron(position + width - 5, y() + height / 2, FL_ORIENT_RIGHT,
                      modern::outline(face, 0.52f), 2);
      position += width;
      part = end + 1;
    }
    fl_pop_clip();
