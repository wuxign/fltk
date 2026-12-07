// This file is distributed under the terms in the FLTK COPYING file.

#include <FL/Fl.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Clock.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_File_Input.H>
#include <FL/Fl_Fill_Dial.H>
#include <FL/Fl_Input_Choice.H>
#include <FL/Fl_Light_Button.H>
#include <FL/Fl_Hor_Value_Slider.H>
#include <FL/Fl_Menu_Button.H>
#include <FL/Fl_Menu_Bar.H>
#include <FL/Fl_Table_Row.H>
#include <FL/fl_draw.H>
#include <FL/platform.H>

#include <algorithm>
#include <cstdio>
#include <memory>
#include <vector>

namespace {
using Pixels = std::vector<unsigned char>;

Pixels capture(Fl_Window& window, int x, int y, int w, int h) {
  window.make_current();
  std::unique_ptr<unsigned char[]> pixels(fl_read_image(nullptr, x, y, w, h));
  if (!pixels) return {};
  return {pixels.get(), pixels.get() + 3 * w * h};
}

void repaint() {
  Fl::flush();
}

bool table_frame_corners() {
  Fl_Double_Window window(200, 100);
  window.color(FL_WHITE);
  Fl_Table_Row table(12, 12, 174, 74);
  table.color(fl_rgb_color(36, 49, 46));
  table.end();
  window.end();
  window.show();
  Fl::check();
  const auto top = capture(window, table.x(), table.y(), table.w(), 1);
  const auto bottom = capture(window, table.x(), table.y() + table.h() - 1, table.w(), 1);
  window.hide();
  return top.size() == bottom.size() && top.size() > 24 &&
         top.front() > 230 && bottom.front() > 230 &&
         top[top.size() - 1] > 230 && bottom[bottom.size() - 1] > 230 &&
         top[top.size() / 2] < 180 && bottom[bottom.size() / 2] < 180;
}

bool value_slider_frame_is_continuous() {
  Fl_Double_Window window(330, 150);
  window.color(FL_WHITE);
  Fl_Hor_Value_Slider horizontal(12, 12, 270, 34);
  Fl_Value_Slider vertical(12, 57, 38, 80);
  for (Fl_Slider* slider : {static_cast<Fl_Slider*>(&horizontal), static_cast<Fl_Slider*>(&vertical)}) {
    slider->color(fl_rgb_color(36, 49, 46));
    slider->value(0.7);
  }
  window.end();
  window.show();
  Fl::check();
  const auto top = capture(window, horizontal.x() + 18, horizontal.y(), 65, 1);
  const auto left = capture(window, vertical.x(), vertical.y() + 12, 1, 50);
  window.hide();
  const auto solid = [](const Pixels& edge) {
    return !edge.empty() && std::all_of(edge.begin(), edge.end(), [](unsigned char c) { return c < 180; });
  };
  return solid(top) && solid(left);
}

bool compact_path_labels() {
  Fl_Double_Window window(260, 80);
  Fl_File_Input input(12, 12, 236, 35);
  input.color(fl_rgb_color(36, 49, 46));
  input.textcolor(FL_WHITE);
  input.value("R:/work/guitest");
  window.end();
  window.show();
  Fl::check();
  const auto band = capture(window, input.x() + 4, input.y() + 2, 65, 10);
  window.hide();
  return std::count_if(band.begin(), band.end(), [](unsigned char c) { return c > 225; }) > 15;
}

struct Fixture {
  Fl_Double_Window window{62, 54, 568, 282, "FLTK paint regression"};
  Fl_Box backdrop{16, 16, 536, 250};
  Fl_Button button{32, 36, 152, 44, "Button"};
  Fl_Light_Button toggle{32, 98, 152, 42, "Switch"};
  Fl_Choice choice{32, 164, 152, 40};
  Fl_Menu_Button menu{214, 164, 152, 40, "Actions"};
  Fl_Button focus_target{214, 36, 150, 44, "Other control"};
  Fl_Input_Choice editable{214, 98, 152, 42};
  Fl_Menu_Bar menu_bar{30, 218, 336, 32};
  Fl_Fill_Dial dial{398, 26, 130, 130};
  Fl_Clock_Output clock{415, 163, 96, 96};

  Fixture() {
    window.end();
    backdrop.box(FL_FLAT_BOX);
    backdrop.color(fl_rgb_color(233, 242, 239));
    toggle.selection_color(fl_rgb_color(0, 108, 92));
    choice.add("Overview|Design|Release");
    choice.value(0);
    menu.add("Overview|Design|Release");
    editable.add("Overview|Design|Release");
    menu_bar.add("Project/More/Overview");
    menu_bar.add("Project/More/Design");
    menu_bar.add("Project/Close");
    dial.bounds(0, 100);
    dial.selection_color(fl_rgb_color(0, 108, 92));
    clock.type(FL_ROUND_CLOCK);
    clock.box(FL_NO_BOX);
    window.show();
    Fl::wait(0.08);
    Fl::check();
    focus_target.take_focus();
    repaint();
  }
};

void mouse(Fl_Widget& widget, int event, int x, int y) {
  Fl::e_x = x;
  Fl::e_y = y;
  Fl::e_keysym = FL_Button + FL_LEFT_MOUSE;
  if (event == FL_PUSH) Fl::pushed(&widget);
  if (event == FL_RELEASE) Fl::pushed(nullptr);
  widget.handle(event);
}

void mouse(Fl_Widget& widget, int event) {
  mouse(widget, event, widget.x() + widget.w() / 2, widget.y() + widget.h() / 2);
}

bool same_after_repaint(Fixture& fixture) {
  auto& window = fixture.window;
  constexpr int x = 28, y = 32, w = 162, h = 114;
  Fl::belowmouse(&fixture.focus_target);
  window.redraw();
  repaint();
  const auto original = capture(window, x, y, w, h);
  for (int i = 0; i < 5; ++i) {
    Fl::belowmouse(&fixture.button);
    mouse(fixture.button, FL_PUSH);
    if (!fixture.button.value()) return false;
    repaint();
    mouse(fixture.button, FL_RELEASE);
    mouse(fixture.toggle, FL_PUSH);
    repaint();
    mouse(fixture.toggle, FL_RELEASE);
    if (!fixture.toggle.value()) return false;
    repaint();
    fixture.toggle.value(0);
    fixture.focus_target.take_focus();
    Fl::belowmouse(&fixture.focus_target);
    repaint();
  }
  const auto updated = capture(window, x, y, w, h);
  return !original.empty() && original == updated;
}

bool dial_restores_pixels(Fixture& fixture, uchar type) {
  auto& dial = fixture.dial;
  dial.type(type);
  dial.value(0);
  fixture.window.redraw();
  repaint();
  const auto original = capture(fixture.window, dial.x(), dial.y(), dial.w(), dial.h());
  const int center_x = dial.x() + dial.w() / 2, center_y = dial.y() + dial.h() / 2;
  mouse(dial, FL_PUSH, dial.x() + 12, center_y);
  mouse(dial, FL_DRAG, center_x, dial.y() + 12);
  mouse(dial, FL_RELEASE, center_x, dial.y() + 12);
  if (dial.value() == 0) return false;
  repaint();
  for (double value : {100., 14., 67., 3., 92., 0.}) {
    dial.value(value);
    repaint();
  }
  const auto updated = capture(fixture.window, dial.x(), dial.y(), dial.w(), dial.h());
  return !original.empty() && original == updated;
}

bool clock_restores_pixels(Fixture& fixture) {
  auto& clock = fixture.clock;
  clock.value(10, 10, 0);
  fixture.window.redraw();
  repaint();
  const auto original = capture(fixture.window, clock.x(), clock.y(), clock.w(), clock.h());
  for (int seconds : {1, 20, 32, 40, 58, 0}) {
    clock.value(10, 10, seconds);
    repaint();
  }
  return !original.empty() && original ==
         capture(fixture.window, clock.x(), clock.y(), clock.w(), clock.h());
}

struct PopupResult {
  int minimum;
  bool painted = false;
};

bool native_corners_clipped(Fl_Window& popup, int minimum) {
  const HWND hwnd = fl_xid(&popup);
  RECT rect{};
  if (!hwnd || !GetWindowRect(hwnd, &rect)) return false;
  const int w = rect.right - rect.left, h = rect.bottom - rect.top;
  const HRGN region = CreateRectRgn(0, 0, 0, 0);
  if (!region) return false;
  bool clipped = GetWindowRgn(hwnd, region) != ERROR &&
      !PtInRegion(region, 0, 0) && !PtInRegion(region, w - 1, 0) &&
      !PtInRegion(region, 0, h - 1) && !PtInRegion(region, w - 1, h - 1) &&
      PtInRegion(region, w / 2, 0) && PtInRegion(region, w / 2, h / 2);
  if (clipped && minimum > 0) {
    const HDC dc = GetDC(hwnd);
    const int extent = int(12 * Fl::screen_scale(popup.screen_num()));
    clipped = dc != nullptr;
    for (int y = 0; clipped && y < extent; ++y) {
      for (int x = 0; x < extent; ++x) {
        if (!PtInRegion(region, x, y)) continue;
        const COLORREF pixel = GetPixel(dc, x, y);
        if (pixel == CLR_INVALID || GetRValue(pixel) < minimum ||
            GetGValue(pixel) < minimum || GetBValue(pixel) < minimum) {
          std::fprintf(stderr, "Native popup pixel at %d,%d has unexpected color 0x%lx.\n",
                       x, y, static_cast<unsigned long>(pixel));
          clipped = false;
          break;
        }
      }
    }
    if (dc) ReleaseDC(hwnd, dc);
  }
  DeleteObject(region);
  return clipped;
}

void inspect_popup(void* data) {
  auto& result = *static_cast<PopupResult*>(data);
  if (auto* popup = Fl::grab()) {
    repaint();
    result.painted = popup->shape() && native_corners_clipped(*popup, result.minimum);
    Fl::e_keysym = FL_Escape;
    Fl::e_state = 0;
    popup->handle(FL_KEYBOARD);
    Fl::awake();
  }
}

int shaped_windows_shown = 0;
bool all_shapes_ready_on_show = true;

LRESULT CALLBACK inspect_show(int code, WPARAM wparam, LPARAM lparam) {
  if (code == HC_ACTION) {
    const auto& message = *reinterpret_cast<const CWPSTRUCT*>(lparam);
    if (message.message == WM_SHOWWINDOW && message.wParam) {
      if (auto* popup = fl_find(message.hwnd)) {
        if (popup->menu_window() && popup->shape()) {
          ++shaped_windows_shown;
          all_shapes_ready_on_show &= native_corners_clipped(*popup, 0);
        }
      }
    }
  }
  return CallNextHookEx(nullptr, code, wparam, lparam);
}

bool open_popup(Fl_Widget& widget, int minimum = 175) {
  PopupResult result{minimum};
  shaped_windows_shown = 0;
  all_shapes_ready_on_show = true;
  const HHOOK hook = SetWindowsHookExW(WH_CALLWNDPROC, inspect_show, nullptr, GetCurrentThreadId());
  Fl::add_timeout(0.1, inspect_popup, &result);
  Fl::e_keysym = ' ';
  Fl::e_state = 0;
  widget.handle(FL_KEYBOARD);
  Fl::remove_timeout(inspect_popup, &result);
  if (hook) UnhookWindowsHookEx(hook);
  return result.painted && shaped_windows_shown >= 1 && all_shapes_ready_on_show;
}

bool input_choice_frame(Fixture& fixture) {
  auto& choice = fixture.editable;
  choice.color(fl_rgb_color(178, 192, 188));
  choice.input()->color(FL_WHITE);
  choice.redraw();
  repaint();
  const auto unfocused = capture(fixture.window, choice.x() + choice.w() / 2, choice.y(), 1, 1);
  choice.menubutton()->take_focus();
  repaint();
  const auto focused = capture(fixture.window, choice.x() + choice.w() / 2, choice.y(), 1, 1);
  const auto interior = capture(fixture.window, choice.x() + 12, choice.y() + 7, choice.w() - 24, 1);
  fixture.focus_target.take_focus();
  choice.color(FL_BACKGROUND2_COLOR);
  return !unfocused.empty() && focused != unfocused && !interior.empty() &&
      std::all_of(interior.begin(), interior.end(), [](unsigned char component) { return component == 255; });
}

bool menu_bar_popups(Fl_Menu_Bar& bar) {
  bool clipped = false;
  const auto inspect = [](void* data) {
    repaint();
    int clipped_windows = 0;
    for (auto* window = Fl::first_window(); window; window = Fl::next_window(window))
      if (window->shape() && native_corners_clipped(*window, 0)) ++clipped_windows;
    *static_cast<bool*>(data) = clipped_windows >= 2;
    if (auto* popup = Fl::grab()) {
      Fl::e_keysym = FL_Escape;
      Fl::e_state = 0;
      popup->handle(FL_KEYBOARD);
      Fl::awake();
    }
  };
  const auto enter_submenu = [](void*) {
    if (auto* popup = Fl::grab()) {
      Fl::e_keysym = FL_Down;
      Fl::e_state = 0;
      popup->handle(FL_KEYBOARD);
      Fl::awake();
    }
  };
  shaped_windows_shown = 0;
  all_shapes_ready_on_show = true;
  const HHOOK hook = SetWindowsHookExW(WH_CALLWNDPROC, inspect_show, nullptr, GetCurrentThreadId());
  Fl::add_timeout(0.08, enter_submenu);
  Fl::add_timeout(0.2, inspect, &clipped);
  const auto* menu = bar.menu();
  menu->pulldown(bar.x(), bar.y(), bar.w(), bar.h(), menu, &bar, nullptr, 1);
  Fl::remove_timeout(enter_submenu);
  Fl::remove_timeout(inspect, &clipped);
  if (hook) UnhookWindowsHookEx(hook);
  return clipped && shaped_windows_shown >= 2 && all_shapes_ready_on_show;
}
} // namespace

int main() {
  Fl::lock();
  if (!Fl::scheme("modern")) return 1;
  Fl::background(245, 247, 246);
  Fl::background2(255, 255, 255);
  const bool path_labels = compact_path_labels();
  const bool table_frame = table_frame_corners();
  if (!table_frame) std::fputs("Table frame has unpainted corner pixels.\n", stderr);
  const bool slider_frame = value_slider_frame_is_continuous();
  if (!slider_frame) std::fputs("Value slider frame breaks at its value/track join.\n", stderr);
  if (!path_labels) std::fputs("Compact file input has no visible directory labels.\n", stderr);
  Fixture fixture;
  const bool buttons = same_after_repaint(fixture);
  if (!buttons) std::fputs("Repeated button and switch draws left changed pixels.\n", stderr);
  const bool fill_dial = dial_restores_pixels(fixture, FL_FILL_DIAL);
  const bool line_dial = dial_restores_pixels(fixture, FL_LINE_DIAL);
  const bool dot_dial = dial_restores_pixels(fixture, FL_NORMAL_DIAL);
  const bool clock = clock_restores_pixels(fixture);
  if (!fill_dial || !line_dial || !dot_dial || !clock)
    std::fprintf(stderr, "Round control repaint: fill=%d line=%d dot=%d clock=%d.\n",
                 fill_dial, line_dial, dot_dial, clock);
  const bool choice = open_popup(fixture.choice);
  const bool menu = open_popup(fixture.menu);
  const bool editable = open_popup(*fixture.editable.menubutton());
  const bool frame = input_choice_frame(fixture);
  const bool nested = menu_bar_popups(fixture.menu_bar);
  if (!frame || !nested)
    std::fprintf(stderr, "Input choice frame=%d, menu bar and nested popup corners=%d.\n", frame, nested);
  fixture.choice.color(fl_rgb_color(36, 59, 56));
  fixture.choice.textcolor(FL_WHITE);
  const bool dark = open_popup(fixture.choice, 24);
  const int screen = fixture.window.screen_num();
  const float scale = Fl::screen_scale(screen);
  Fl::screen_scale(screen, 1.25f);
  Fl::check();
  const bool fractional = open_popup(fixture.choice, 24);
  const bool fractional_nested = menu_bar_popups(fixture.menu_bar);
  Fl::screen_scale(screen, scale);
  if (!fractional_nested) std::fputs("Nested popup corners failed at 125%.\n", stderr);
  if (!choice || !menu || !editable || !dark || !fractional)
    std::fprintf(stderr, "Native popup corner checks: choice=%d menu=%d editable=%d dark=%d 125%%=%d.\n",
                 choice, menu, editable, dark, fractional);
  return path_labels && table_frame && slider_frame && buttons && fill_dial && line_dial && dot_dial && clock &&
         choice && menu && editable && frame && nested && dark && fractional && fractional_nested ? 0 : 1;
}
