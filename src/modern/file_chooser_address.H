#ifndef MODERN_FILE_CHOOSER_ADDRESS_H
#define MODERN_FILE_CHOOSER_ADDRESS_H

#include "design.H"
#include <FL/Fl_File_Chooser.H>
#include <FL/filename.H>
#include <FL/fl_ask.H>
#include <string>

namespace modern {
class FileChooserName : public Fl_File_Input {
  void draw() override { Fl_Input::draw(); }
  int handle(int event) override { return Fl_Input::handle(event); }

public:
  using Fl_File_Input::Fl_File_Input;
};

inline bool has_modern_chooser_layout(const Fl_File_Input* filename) {
  return dynamic_cast<const FileChooserName*>(filename) != nullptr;
}

class FileChooserAddress : public Fl_Input {
  Fl_File_Chooser& chooser_;
  bool editing_ = false;

  std::string path() const {
    std::string value = chooser_.directory();
    if (value.size() == 2 && value[1] == ':') value += '/';
    return value;
  }

  void edit() {
    const auto current = path();
    value(current.c_str());
    editing_ = true;
    Fl::focus(this);
    insert_position(size(), 0);
    redraw();
  }

  std::string crumbs(int click = -1) {
    const auto current = path();
    fl_font(textfont(), textsize());
    int left = x() + 12;
    for (std::size_t start = 0; start < current.size();) {
      const auto slash = current.find('/', start);
      const auto end = slash == std::string::npos ? current.size() : slash + 1;
      const auto length = (slash == start || slash == std::string::npos) ? end - start : slash - start;
      const char* label = current.data() + start;
      const int text_width = int(fl_width(label, int(length)) + 0.5);
      const int right = left + text_width + 20;
      if (click >= left - 4 && click < right - 4) return current.substr(0, end);
      if (click < 0) {
        fl_color(FL_FOREGROUND_COLOR);
        fl_draw(label, int(length), left, y() + (h() + fl_height()) / 2 - fl_descent());
        if (end < current.size())
          chevron(right - 9, y() + h() / 2, FL_ORIENT_RIGHT,
                  outline(FL_BACKGROUND2_COLOR, 0.55f), 3);
      }
      left = right;
      start = end;
    }
    return {};
  }

  void draw() override {
    if (editing_) {
      Fl_Input::draw();
      return;
    }
    surface(x(), y(), w(), h(), color(), outline(color()), field_radius);
    fl_push_clip(x() + 6, y(), w() - 12, h());
    crumbs();
    fl_pop_clip();
    if (focused(*this)) modern::focus(x(), y(), w(), h(), color(), field_radius);
  }

  int handle(int event) override {
    const int key = Fl::event_key();
    if ((event == FL_SHORTCUT || event == FL_KEYDOWN) && Fl::event_ctrl() && key == 'l') {
      edit();
      return 1;
    }
    if (event == FL_UNFOCUS && editing_) {
      editing_ = false;
      redraw();
    }
    if (editing_) {
      if (event == FL_KEYDOWN && (key == FL_Escape || key == FL_Enter || key == FL_KP_Enter)) {
        if (key != FL_Escape) {
          char absolute[FL_PATH_MAX];
          const auto current = path();
          fl_filename_absolute(absolute, sizeof(absolute), value(), current.c_str());
          if (!*value() || !fl_filename_isdir(absolute)) {
            fl_beep(FL_BEEP_ERROR);
            edit();
            return 1;
          }
          chooser_.directory(absolute);
        }
        editing_ = false;
        redraw();
        return 1;
      }
      return Fl_Input::handle(event);
    }
    if (event == FL_PUSH) {
      const auto directory = crumbs(Fl::event_x());
      if (directory.empty()) edit();
      else chooser_.directory(directory.c_str());
      return 1;
    }
    if (event == FL_KEYDOWN && (key == FL_Enter || key == ' ')) {
      edit();
      return 1;
    }
    if (event == FL_FOCUS || event == FL_UNFOCUS) {
      redraw();
      return 1;
    }
    return event == FL_ENTER || event == FL_MOVE || event == FL_RELEASE;
  }

public:
  FileChooserAddress(int x, int y, int w, int h, Fl_File_Chooser& chooser)
    : Fl_Input(x, y, w, h), chooser_(chooser) {
    tooltip("Click a folder to navigate. Click empty space or press Ctrl+L to edit the path.");
  }
};
}

#endif
