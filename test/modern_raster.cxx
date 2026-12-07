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

bool quality(float scale, const char* prefix) {
#if defined(FLTK_USE_WAYLAND)
  auto& display = Fl_Graphics_Driver::default_driver();
  const float previous_scale = display.scale();
  display.scale(scale);
  Fl_Image_Surface surface(width, height, 1);
  display.scale(previous_scale);
#else
  Fl_Image_Surface surface(edge(width, scale), edge(height, scale));
#endif
  Fl_Surface_Device::push_current(&surface);
  auto& driver = *fl_graphics_driver;
  driver.scale(scale);
  // Xlib builds without Xft disable user zoom. Force the coordinate
  // mapping on this test surface so the compositor is still exercised.
  if (driver.scale() != scale) driver.Fl_Graphics_Driver::scale(scale);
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
  driver.scale(1);
  if (driver.scale() != 1) driver.Fl_Graphics_Driver::scale(1);
  std::unique_ptr<Fl_RGB_Image> image(surface.image());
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
         classic.hits == animated.hits && classic.misses == animated.misses;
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
  return ok ? 0 : 1;
}
