// This file is distributed under the terms in the FLTK COPYING file.

#include "../src/modern/raster.H"
#include <FL/Fl.H>
#include <FL/Fl_Graphics_Driver.H>
#include <FL/Fl_Image_Surface.H>
#include <FL/fl_draw.H>
#include <FL/platform.H>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>

namespace {
using namespace modern::raster;
constexpr int width = 220, height = 146;

int edge(int logical, float scale) {
  return Fl_Scalable_Graphics_Driver::floor(logical, scale);
}

int red(const Fl_RGB_Image& image, int x, int y) {
  const int stride = image.ld() ? image.ld() : image.data_w()*image.d();
  return image.array[y*stride + x*image.d()];
}

bool save(const char* prefix, float scale, const Fl_RGB_Image& image) {
  const std::string path = std::string(prefix) + "-" + std::to_string(int(scale*100)) + ".ppm";
  FILE* file = std::fopen(path.c_str(), "wb");
  if (!file) return false;
  std::fprintf(file, "P6\n%d %d\n255\n", image.data_w(), image.data_h());
  const int stride = image.ld() ? image.ld() : image.data_w()*image.d();
  bool ok = true;
  for (int y = 0; y < image.data_h(); ++y) {
    for (int x = 0; x < image.data_w(); ++x)
      ok = (std::fwrite(image.array + y*stride + x*image.d(), 1, 3, file) == 3) && ok;
  }
  return std::fclose(file) == 0 && ok;
}

std::unique_ptr<Fl_Image_Surface> scaled_surface(int w, int h, float scale) {
#if defined(FLTK_USE_WAYLAND)
  auto& display = Fl_Graphics_Driver::default_driver();
  const float previous_scale = display.scale();
  display.scale(scale);
  std::unique_ptr<Fl_Image_Surface> surface(new Fl_Image_Surface(w, h, 1));
  display.scale(previous_scale);
  return surface;
#else
  return std::unique_ptr<Fl_Image_Surface>(new Fl_Image_Surface(edge(w, scale), edge(h, scale)));
#endif
}

void set_test_scale(Fl_Graphics_Driver& driver, float scale) {
  driver.scale(scale);
  // Xlib builds without Xft disable user zoom. Force the coordinate
  // mapping on this test surface so the compositor is still exercised.
  if (driver.scale() != scale) driver.Fl_Graphics_Driver::scale(scale);
}

bool quality(float scale, const char* prefix) {
  const auto surface = scaled_surface(width, height, scale);
  Fl_Surface_Device::push_current(surface.get());
  auto& driver = *fl_graphics_driver;
  set_test_scale(driver, scale);
  fl_color(FL_WHITE);
  fl_rectf(0, 0, width, height);
  fl_color(FL_BLACK);
  fl_rounded_rectf(13, 11, 79, 35, 9);
  fl_rounded_rect(13, 56, 79, 35, 9);
  const Point mark[] = {{107, 82}, {116, 91}, {134, 75}};
  bool drawn = circle(driver, 107, 11, 35);
  drawn &= ellipse(driver, 154, 11, 49, 35, 2);
  drawn &= polyline(driver, mark, 3, 3);
  drawn &= line(driver, {154, 85}, {178, 70}, 2);
  drawn &= arc(driver, 20, 95, 42, -20, 200, 4, true);
  fl_push_clip(186, 50, 10, 67);
  drawn &= circle(driver, 176, 52, 32);
  fl_rectf(176, 101, 32, 12);
  fl_pop_clip();
  const bool preserved = driver.scale() == scale && fl_color() == FL_BLACK;
  set_test_scale(driver, 1);
  std::unique_ptr<Fl_RGB_Image> image(surface->image());
  Fl_Surface_Device::pop_current();
  if (!image || !image->array) return false;
  if (prefix && !save(prefix, scale, *image)) return false;
  if (!drawn || !preserved) {
    std::fprintf(stderr, "Primitive support=%d, drawing state preserved=%d\n", drawn, preserved);
    return false;
  }

  // Check the joins between solid rectangles and cached corner tiles.
  for (int col = edge(20, scale); col < edge(85, scale); ++col)
    if (red(*image, col, edge(20, scale)) > 8) return false;
  if (red(*image, edge(45, scale), edge(72, scale)) < 248) return false;
  if (red(*image, edge(124, scale), edge(28, scale)) > 8) return false;
  if (red(*image, edge(178, scale), edge(28, scale)) < 248) return false;
  if (red(*image, edge(41, scale), edge(97, scale)) > 8 ||
      red(*image, edge(41, scale), edge(134, scale)) < 248) return false;

  // Check partial coverage in each primitive and physical clipping.
  for (const auto& area : {Point{13, 11}, Point{107, 11}, Point{154, 11},
                           Point{105, 74}, Point{152, 67}, Point{20, 95}}) {
    int partial = 0;
    for (int y = edge(int(area.y), scale); y < edge(int(area.y + 24), scale); ++y)
      for (int x = edge(int(area.x), scale); x < edge(int(area.x + 23), scale); ++x) {
        const int value = red(*image, x, y);
        partial += value > 8 && value < 247;
      }
    if (partial < 4) return false;
  }
  // Cairo and the scalable drivers may snap a logical clip to different
  // pixels. Compare against a native rectangle under the same clip.
  for (int x = edge(180, scale); x < edge(202, scale); ++x)
    if (red(*image, x, edge(67, scale)) != red(*image, x, edge(106, scale))) return false;
  if (red(*image, edge(190, scale), edge(67, scale)) > 8 ||
      red(*image, edge(180, scale), edge(67, scale)) < 248) return false;
  return true;
}

bool cache_and_classic() {
  Fl_Image_Surface surface(240, 240);
  Fl_Surface_Device::push_current(&surface);
  auto& driver = *fl_graphics_driver;
  driver.scale(1);
  Fl::scheme("modern");
  fl_color(FL_BLACK);
  fl_rounded_rectf(2, 2, 70, 30, 8);
  const auto warm = cache_stats();
  const auto start = std::chrono::steady_clock::now();
  for (int i = 0; i < 512; ++i) {
    fl_color(i % 2 ? FL_RED : FL_BLACK);
    fl_rounded_rectf(3, 4, 70, 30, 8);
  }
  const auto hot = cache_stats();
  const auto us = std::chrono::duration_cast<std::chrono::microseconds>(
      std::chrono::steady_clock::now() - start).count();
  std::printf("512 warmed rounded boxes: %lld us, %zu mask hits, %zu misses\n",
              static_cast<long long>(us), hot.hits - warm.hits, hot.misses - warm.misses);
  for (int d = 16; d < 125; ++d) circle(driver, 1, 1, d);
  const auto bounded = cache_stats();
  circle(driver, 1, 1, 200);
  const auto uncached = cache_stats();
  arc(driver, 1, 1, 48, 17, 110, 4, false);
  const auto animated = cache_stats();
  fl_push_clip(150, 150, 40, 40);
  circle(driver, 1, 1, 47);
  fl_pop_clip();
  const auto clipped = cache_stats();
  Fl::scheme("none");
  fl_rounded_rectf(1, 1, 80, 40, 8);
  fl_rounded_rect(1, 1, 80, 40, 8);
  const auto classic = cache_stats();
  Fl_Surface_Device::pop_current();
  return hot.hits - warm.hits == 512*4 && hot.misses == warm.misses &&
         bounded.entries <= cache_entry_limit && bounded.bytes <= cache_byte_limit &&
         uncached.entries == bounded.entries && uncached.bytes == bounded.bytes &&
         uncached.misses == bounded.misses + 1 &&
         animated.entries == uncached.entries && animated.bytes == uncached.bytes &&
         animated.misses == uncached.misses + 1 &&
         clipped.hits == animated.hits && clipped.misses == animated.misses &&
         classic.hits == animated.hits && classic.misses == animated.misses;
}

bool fine_coverage() {
  Fl_Image_Surface surface(112, 48);
  Fl_Surface_Device::push_current(&surface);
  auto& driver = *fl_graphics_driver;
  fl_color(FL_WHITE);
  fl_rectf(0, 0, 112, 48);
  fl_color(FL_BLACK);
  bool ok = line(driver, {8, 10.5}, {46, 10.5}, 0.25);
  ok &= line(driver, {8, 16}, {46, 16}, 0.25);
  ok &= circle(driver, 60, 10, 1);
  ok &= ellipse(driver, 70, 10, 5, 1);
  ok &= rounded_rect(driver, 82, 10, 24, 32, 3, 5);
  std::unique_ptr<Fl_RGB_Image> image(surface.image());
  Fl_Surface_Device::pop_current();
  if (!ok || !image || !image->array) return false;
  const auto matches = [&](int x, int y, int expected) {
    return std::abs(red(*image, x, y) - expected) <= 3;
  };
  return matches(22, 10, 191) && matches(22, 9, 255) &&
         matches(22, 15, 223) && matches(22, 16, 223) &&
         matches(60, 10, 55) && matches(72, 10, 0) &&
         matches(84, 23, 0) && matches(92, 23, 255);
}

bool fill_and_stroke_keys() {
  constexpr float factor = 0.5f;
  const auto surface = scaled_surface(104, 44, factor);
  Fl_Surface_Device::push_current(surface.get());
  auto& driver = *fl_graphics_driver;
  set_test_scale(driver, factor);
  fl_color(FL_WHITE);
  fl_rectf(0, 0, 104, 44);
  fl_color(FL_BLACK);
  const auto start = cache_stats();
  bool ok = rounded_rect(driver, 2, 2, 32, 32, 8);
  const auto filled = cache_stats();
  ok &= rounded_rect(driver, 36, 2, 32, 32, 8, 1);
  ok &= rounded_rect(driver, 70, 2, 32, 32, 8);
  const auto finished = cache_stats();
  set_test_scale(driver, 1);
  std::unique_ptr<Fl_RGB_Image> image(surface->image());
  Fl_Surface_Device::pop_current();
  if (!ok || !image || !image->array) return false;
  // The old snapped stroke could share a fill key or lose a side at
  // 50%. Check both the empty interior and the two fractional edges.
  return filled.misses - start.misses <= 1 && filled.hits - start.hits >= 3 &&
         finished.misses > filled.misses &&
         red(*image, 3, 3) < 16 && red(*image, 20, 3) > 248 && red(*image, 37, 3) < 16 &&
         std::abs(red(*image, 25, 1) - 127) < 4 &&
         std::abs(red(*image, 25, 16) - 127) < 4;
}

bool large_shapes(const char* prefix) {
  Fl_Image_Surface surface(1120, 716);
  Fl_Surface_Device::push_current(&surface);
  auto& driver = *fl_graphics_driver;
  fl_color(FL_WHITE);
  fl_rectf(0, 0, 1120, 716);
  fl_color(FL_BLACK);
  bool ok = ellipse(driver, 10, 10, 1040, 124);
  ok &= arc(driver, 12, 146, 610, -20, 200, 3, true);
  ok &= rounded_rect(driver, 620, 140, 1040, 1040, 520, 3);
  ok &= line(driver, {10, 700.5}, {610, 700.5}, 0.5);
  fl_push_clip(870, 290, 35, 24);
  // An enormous offscreen shape is still cheap with a small visible clip.
  ok &= circle(driver, -4500, -4670, 10000);
  fl_pop_clip();
  const bool limited = !ellipse(driver, -4500, -4500, 10000, 10000);
  std::unique_ptr<Fl_RGB_Image> image(surface.image());
  Fl_Surface_Device::pop_current();
  if (!ok || !limited || !image || !image->array) return false;
  if (prefix) {
    const std::string name = std::string(prefix) + "-large";
    if (!save(name.c_str(), 1, *image)) return false;
  }
  for (int x = 11; x < 1049; ++x)
    if (red(*image, x, 72) > 8) return false;
  for (int x = 12; x < 609; ++x)
    if (std::abs(red(*image, x, 700) - 127) > 3 || red(*image, x, 701) < 248) return false;
  return red(*image, 317, 147) < 16 && red(*image, 317, 449) > 248 &&
         red(*image, 620, 659) < 24 && red(*image, 632, 659) > 248 &&
         red(*image, 880, 300) < 16 && red(*image, 850, 300) > 248;
}

bool fractional_tiles() {
  constexpr float scale = 1.25f;
  const auto surface = scaled_surface(640, 70, scale);
  Fl_Surface_Device::push_current(surface.get());
  auto& driver = *fl_graphics_driver;
  set_test_scale(driver, scale);
  fl_color(FL_WHITE);
  fl_rectf(0, 0, 640, 70);
  fl_color(FL_BLACK);
  const bool drawn = line(driver, {-37, 26}, {620, 26}, 0.6);
  set_test_scale(driver, 1);
  std::unique_ptr<Fl_RGB_Image> image(surface->image());
  Fl_Surface_Device::pop_current();
  if (!drawn || !image || !image->array) return false;
  const int row = edge(26, scale);
  for (int x = 5; x < edge(618, scale); ++x)
    if (std::abs(red(*image, x, row) - 64) > 3 || red(*image, x, row + 1) < 248) return false;
  return true;
}

bool clipped_repaint(float scale) {
  const auto surface = scaled_surface(224, 96, scale);
  Fl_Surface_Device::push_current(surface.get());
  auto& driver = *fl_graphics_driver;
  set_test_scale(driver, scale);
  fl_color(FL_WHITE);
  fl_rectf(0, 0, 224, 96);
  fl_color(FL_BLACK);
  bool ok = arc(driver, 13, 13, 69, -25, 280, 2, false);
  fl_push_clip(142, 9, 23, 77);
  ok &= arc(driver, 125, 13, 69, -25, 280, 2, false);
  fl_pop_clip();
  set_test_scale(driver, 1);
  std::unique_ptr<Fl_RGB_Image> image(surface->image());
  Fl_Surface_Device::pop_current();
  if (!ok || !image || !image->array) return false;
  const int offset = edge(112, scale);
  for (int row = edge(9, scale); row < edge(86, scale); ++row)
    for (int col = edge(142, scale); col < edge(165, scale); ++col)
      if (std::abs(red(*image, col, row) - red(*image, col - offset, row)) > 1) return false;
  return true;
}

void icon_benchmark() {
  Fl_Image_Surface surface(140, 140);
  Fl_Surface_Device::push_current(&surface);
  auto& driver = *fl_graphics_driver;
  fl_color(FL_BLACK);
  const auto draw = [&](bool varying) {
    const auto before = cache_stats();
    const auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < 256; ++i) {
      const double angle = varying ? i + 30.0 : 210.0;
      arc(driver, 16, 16, 52, -20, angle, 2, !varying);
      const Point glyph[] = {{90, 25}, {93, 29 + (varying ? i / 64.0 : 0)}, {100, 21}};
      polyline(driver, glyph, 3, 0.75);
    }
    const auto end = cache_stats();
    const auto us = std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now() - start).count();
    std::printf("256 arc/glyph pairs (%s): %lld us, %zu hits, %zu masks generated\n",
                varying ? "varying" : "repeated", static_cast<long long>(us),
                end.hits - before.hits, end.misses - before.misses);
  };
  draw(false);
  draw(true);
  Fl_Surface_Device::pop_current();
}
} // namespace

int main(int argc, char** argv) {
#if defined(FLTK_USE_WAYLAND)
  if (!std::getenv("WAYLAND_DISPLAY") && !std::getenv("DISPLAY")) return 77;
#elif !defined(_WIN32)
  if (!std::getenv("DISPLAY")) return 77;
#endif
  fl_open_display();
  if (!Fl::scheme("modern")) return 1;
  bool ok = true;
  for (float scale : {0.8f, 1.0f, 1.25f, 1.5f, 1.75f, 2.0f}) {
    if (!quality(scale, argc > 1 ? argv[1] : nullptr)) {
      std::fprintf(stderr, "Raster quality or clipping failed at %.2fx\n", double(scale));
      ok = false;
    }
  }
  if (!cache_and_classic()) {
    std::fputs("Mask cache or classic scheme isolation failed\n", stderr);
    ok = false;
  }
  if (!fine_coverage()) {
    std::fputs("Hairline, tiny icon, or wide outline coverage failed\n", stderr);
    ok = false;
  }
  if (!fill_and_stroke_keys()) {
    std::fputs("Filled and outlined corner masks were not isolated at 50%\n", stderr);
    ok = false;
  }
  if (!large_shapes(argc > 1 ? argv[1] : nullptr) || !fractional_tiles()) {
    std::fputs("Large primitive tiling, clipping, or resource limit failed\n", stderr);
    ok = false;
  }
  icon_benchmark();
  for (float scale : {1.25f, 1.5f}) {
    if (!clipped_repaint(scale)) {
      std::fprintf(stderr, "Clipped repaint differs from full draw at %.2fx\n", double(scale));
      ok = false;
    }
  }
  return ok ? 0 : 1;
}
