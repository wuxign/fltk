// This file is distributed under the terms in the FLTK COPYING file.

#include "raster.H"
#include <FL/Fl.H>
#include <FL/Fl_Graphics_Driver.H>
#include <FL/Fl_RGB_Image.H>
#include <FL/fl_config.h>
#if defined(FLTK_USE_WAYLAND)
#include "../drivers/Cairo/Fl_Cairo_Graphics_Driver.H"
#elif defined(__APPLE__) && !defined(FLTK_USE_X11)
#include <ApplicationServices/ApplicationServices.h>
#endif
#include <algorithm>
#include <array>
#include <cmath>
#include <list>
#include <vector>

namespace modern {
namespace raster {
namespace {

struct Rect { int x, y, w, h; };

enum class Shape { corner, ellipse, arc, path };
struct Key {
  Shape shape;
  int w, h;
  std::array<int, 20> parameters;
  bool operator==(const Key& other) const {
    return shape == other.shape && w == other.w && h == other.h && parameters == other.parameters;
  }
};

using Bytes = std::vector<uchar>;
struct Mask {
  Key key;
  Bytes alpha;
};

constexpr int max_mask_side = 512;
constexpr int max_cache_mask_bytes = 16 * 1024;
constexpr int path_precision = 64;
constexpr std::size_t cached_path_points = 8;

class Masks {
  std::list<Mask> entries_;
  Bytes uncached_;
  std::size_t bytes_ = 0, hits_ = 0, misses_ = 0;

public:
  template<class Sample>
  const Bytes& get(const Key& key, bool cacheable, Sample sample) {
    const std::size_t size = std::size_t(key.w) * key.h;
    cacheable = cacheable && size <= max_cache_mask_bytes;
    if (cacheable) {
      auto found = std::find_if(entries_.begin(), entries_.end(),
                                [&](const Mask& mask) { return mask.key == key; });
      if (found != entries_.end()) {
        ++hits_;
        entries_.splice(entries_.begin(), entries_, found);
        return entries_.front().alpha;
      }
    }
    ++misses_;
    Bytes* alpha = &uncached_;
    if (cacheable) {
      while (entries_.size() >= cache_entry_limit || bytes_ + size > cache_byte_limit) {
        bytes_ -= entries_.back().alpha.size();
        entries_.pop_back();
      }
      entries_.push_front({key, {}});
      alpha = &entries_.front().alpha;
      bytes_ += size;
    }
    alpha->resize(size);
    for (int y = 0; y < key.h; ++y)
      for (int x = 0; x < key.w; ++x)
        (*alpha)[std::size_t(y) * key.w + x] = static_cast<uchar>(255 * sample(x, y) + 0.5);
    return *alpha;
  }

  CacheStats stats() const { return {entries_.size(), bytes_, hits_, misses_}; }
};

Masks& masks() {
  static thread_local Masks cache;
  return cache;
}

// Snap both edges, as FLTK's scalable rectf() does. Rounding the size
// independently leaves a gap between tiles at fractional zoom.
int edge(int value, float scale) {
  return Fl_Scalable_Graphics_Driver::floor(value, scale);
}

Rect pixels(const Rect& logical, float scale) {
  const int x = edge(logical.x, scale), y = edge(logical.y, scale);
  return {x, y, edge(logical.x + logical.w, scale) - x, edge(logical.y + logical.h, scale) - y};
}

float raster_scale(Fl_Graphics_Driver& driver) {
#if defined(FLTK_USE_WAYLAND)
  // Cairo's matrix includes the compositor buffer scale as well as FLTK zoom.
  auto* cairo = dynamic_cast<Fl_Cairo_Graphics_Driver*>(&driver);
  if (cairo && cairo->cr()) {
    cairo_matrix_t transform;
    cairo_get_matrix(cairo->cr(), &transform);
    if (transform.xx > 0) return float(transform.xx);
  }
#elif defined(__APPLE__) && !defined(FLTK_USE_X11)
  if (driver.has_feature(Fl_Graphics_Driver::NATIVE) && driver.gc()) {
    const auto size = CGContextConvertSizeToDeviceSpace(static_cast<CGContextRef>(driver.gc()),
                                                        CGSizeMake(1, 0));
    const double scale = std::hypot(size.width, size.height);
    if (scale > 0) return float(scale);
  }
#endif
  return driver.scale();
}

double coverage(double distance) {
  return (std::max)(0.0, (std::min)(1.0, 0.5 - distance));
}

// Approximate signed distance near the ellipse boundary using the gradient
// of its implicit equation. This gives a transition one device pixel wide.
double oval_coverage(double x, double y, double rx, double ry) {
  if (rx <= 0 || ry <= 0) return 0;
  if (rx == ry) return coverage(std::hypot(x, y) - rx);
  const double nx = x / rx, ny = y / ry;
  const double gradient = 2 * std::hypot(nx / rx, ny / ry);
  return gradient == 0 ? 1 : coverage((nx * nx + ny * ny - 1) / gradient);
}

void composite(Fl_Graphics_Driver& driver, const Rect& destination, const Key& key,
               const Bytes& alpha) {
  int logical_w = destination.w, logical_h = destination.h;
  int stride = key.w, height = key.h;
#ifdef _WIN32
  const float scale = driver.scale();
  // GDI's draw_rgb stretches to its cache size before clipping to the
  // requested logical rectangle. Pad the bitmap so the visible pixels
  // still map 1:1. This keeps the existing driver clip and DC transform.
  if (dynamic_cast<Fl_Scalable_Graphics_Driver*>(&driver) && scale != int(scale) &&
      driver.has_feature(Fl_Graphics_Driver::NATIVE)) {
    while (edge(logical_w + 1, scale) < key.w) ++logical_w;
    while (edge(logical_h + 1, scale) < key.h) ++logical_h;
    stride = edge(logical_w + 1, scale);
    height = edge(logical_h + 1, scale);
  }
#endif
  static thread_local Bytes rgba;
  rgba.resize(std::size_t(stride) * height * 4);
  uchar red, green, blue;
  Fl::get_color(driver.color(), red, green, blue);
  for (int y = 0; y < key.h; ++y) {
    uchar* row = rgba.data() + std::size_t(y) * stride * 4;
    for (int x = 0; x < key.w; ++x) {
      row[4*x] = red;
      row[4*x + 1] = green;
      row[4*x + 2] = blue;
      row[4*x + 3] = alpha[std::size_t(y) * key.w + x];
    }
    std::fill(row + 4*key.w, row + 4*stride, 0);
  }
  std::fill(rgba.begin() + std::size_t(key.h) * stride * 4, rgba.end(), 0);
  Fl_RGB_Image image(rgba.data(), stride, height, 4);
  image.scale(logical_w, logical_h, 0, 1);
  image.draw(destination.x, destination.y);
}

void draw_corner(Fl_Graphics_Driver& driver, const Rect& tile, bool right, bool bottom,
                 int stroke) {
  const float scale = raster_scale(driver);
  const Rect physical = pixels(tile, scale);
  if (physical.w <= 0 || physical.h <= 0) return;
  const int inset_x = right ? edge(tile.x + tile.w, scale) - edge(tile.x + tile.w - stroke, scale)
                            : edge(tile.x + stroke, scale) - physical.x;
  const int inset_y = bottom ? edge(tile.y + tile.h, scale) - edge(tile.y + tile.h - stroke, scale)
                             : edge(tile.y + stroke, scale) - physical.y;
  const Key key{Shape::corner, physical.w, physical.h, {right, bottom, inset_x, inset_y}};
  const Bytes& alpha = masks().get(key, true, [&](int x, int y) {
    const double dx = (right ? x : key.w - 1 - x) + 0.5;
    const double dy = (bottom ? y : key.h - 1 - y) + 0.5;
    const double outer = oval_coverage(dx, dy, key.w, key.h);
    const double inner = stroke ? oval_coverage(dx, dy, key.w - inset_x, key.h - inset_y) : 0;
    return (std::max)(0.0, outer - inner);
  });
  composite(driver, tile, key, alpha);
}

bool supports_masks(Fl_Graphics_Driver& driver) {
  return &driver == fl_graphics_driver && driver.can_do_alpha_blending() &&
         !driver.has_feature(Fl_Graphics_Driver::PRINTER);
}

double segment_distance_squared(Point p, Point a, Point b) {
  const double dx = b.x - a.x, dy = b.y - a.y;
  const double length = dx * dx + dy * dy;
  const double fraction = length == 0 ? 0 : ((p.x - a.x) * dx + (p.y - a.y) * dy) / length;
  const double t = (std::max)(0.0, (std::min)(1.0, fraction));
  const double x = p.x - a.x - t * dx, y = p.y - a.y - t * dy;
  return x*x + y*y;
}

} // namespace

CacheStats cache_stats() { return masks().stats(); }

bool rounded_rect(Fl_Graphics_Driver& driver, int x, int y, int w, int h, int radius, int stroke) {
  if (w <= 0 || h <= 0) return true;
  if (!supports_masks(driver)) return false;
  const int r = (std::min)(radius, (std::min)(w, h) / 2);
  if (stroke > r && r > 0) return false;
  if (r <= 0) {
    if (!stroke) driver.rectf(x, y, w, h);
    else driver.rect(x, y, w, h);
    return true;
  }
  if (r * double(raster_scale(driver)) + 1 > max_mask_side) return false;
  // Keep the flat interior and straight edges on the existing rectangle path.
  if (w > 2 * r) {
    driver.rectf(x + r, y, w - 2 * r, stroke ? stroke : h);
    if (stroke) driver.rectf(x + r, y + h - stroke, w - 2 * r, stroke);
  }
  if (h > 2 * r) {
    const int width = stroke ? stroke : r;
    driver.rectf(x, y + r, width, h - 2 * r);
    driver.rectf(x + w - width, y + r, width, h - 2 * r);
  }
  for (int corner = 0; corner < 4; ++corner) {
    const bool right = (corner & 1) != 0, bottom = (corner & 2) != 0;
    draw_corner(driver, {x + (right ? w - r : 0), y + (bottom ? h - r : 0), r, r},
                right, bottom, stroke);
  }
  return true;
}

bool ellipse(Fl_Graphics_Driver& driver, int x, int y, int w, int h, int stroke) {
  if (w <= 0 || h <= 0) return true;
  if (!supports_masks(driver)) return false;
  const Rect bounds{x, y, w, h};
  const float scale = raster_scale(driver);
  const Rect outer = pixels(bounds, scale);
  if (outer.w <= 0 || outer.h <= 0) return true;
  if (outer.w > max_mask_side || outer.h > max_mask_side) return false;
  const int inset = (std::min)(stroke, (std::min)(w, h) / 2 + 1);
  const Rect inner = pixels({x + inset, y + inset, w - 2*inset, h - 2*inset}, scale);
  const int inner_x = inner.x - outer.x, inner_y = inner.y - outer.y;
  const Key key{Shape::ellipse, outer.w, outer.h, {stroke != 0, inner_x, inner_y, inner.w, inner.h}};
  const Bytes& alpha = masks().get(key, true, [&](int col, int row) {
    const double px = col + 0.5, py = row + 0.5;
    const double outer_alpha = oval_coverage(px - outer.w/2.0, py - outer.h/2.0,
                                             outer.w/2.0, outer.h/2.0);
    if (!stroke) return outer_alpha;
    const double inner_alpha = oval_coverage(px - inner_x - inner.w/2.0, py - inner_y - inner.h/2.0,
                                             inner.w/2.0, inner.h/2.0);
    return (std::max)(0.0, outer_alpha - inner_alpha);
  });
  composite(driver, bounds, key, alpha);
  return true;
}

bool circle(Fl_Graphics_Driver& driver, int x, int y, int diameter, int stroke) {
  return ellipse(driver, x, y, diameter, diameter, stroke);
}

bool arc(Fl_Graphics_Driver& driver, int x, int y, int diameter, double first, double last,
         int stroke, bool cacheable) {
  if (diameter <= 0 || stroke <= 0 || last <= first) return true;
  if (last - first >= 360) return circle(driver, x, y, diameter, stroke);
  if (!supports_masks(driver)) return false;
  const Rect bounds{x, y, diameter, diameter};
  const float scale = raster_scale(driver);
  const Rect outer = pixels(bounds, scale);
  if (outer.w <= 0 || outer.h <= 0) return true;
  if (outer.w > max_mask_side || outer.h > max_mask_side) return false;
  constexpr double turn = 6.283185307179586;
  constexpr int angle_units = 360 * 64;
  const int start = int(std::round(std::fmod(first, 360.0) * 64));
  const int sweep = int(std::round((last - first) * 64));
  const int thickness = int(std::round(stroke * scale * path_precision));
  const Key key{Shape::arc, outer.w, outer.h, {start, sweep, thickness}};
  const double a = start * turn / angle_units;
  const double span = sweep * turn / angle_units;
  const double cx = outer.w / 2.0, cy = outer.h / 2.0;
  const double half_stroke = (std::min)({cx, cy, double(thickness) / (2 * path_precision)});
  const double radius = (std::min)(cx, cy) - half_stroke;
  const Point from{radius * std::cos(a), radius * std::sin(a)};
  const Point to{radius * std::cos(a + span), radius * std::sin(a + span)};
  const Bytes& alpha = masks().get(key, cacheable, [&](int col, int row) {
    const double dx = col + 0.5 - cx, dy = cy - row - 0.5;
    const double radial_distance = std::abs(std::hypot(dx, dy) - radius);
    if (radial_distance >= half_stroke + 0.5) return 0.0;
    double angle = std::fmod(std::atan2(dy, dx) - a, turn);
    if (angle < 0) angle += turn;
    if (angle <= span) return coverage(radial_distance - half_stroke);
    const double cap = (std::min)(std::hypot(dx - from.x, dy - from.y),
                                  std::hypot(dx - to.x, dy - to.y));
    return coverage(cap - half_stroke);
  });
  composite(driver, bounds, key, alpha);
  return true;
}

bool polyline(Fl_Graphics_Driver& driver, const Point* points, std::size_t count, double stroke) {
  if (count < 2 || stroke <= 0) return true;
  if (!supports_masks(driver)) return false;
  const float scale = raster_scale(driver);
  double left = points[0].x, top = points[0].y, right = left, bottom = top;
  for (std::size_t i = 1; i < count; ++i) {
    left = (std::min)(left, points[i].x);
    top = (std::min)(top, points[i].y);
    right = (std::max)(right, points[i].x);
    bottom = (std::max)(bottom, points[i].y);
  }
  const double margin = stroke/2 + 1/scale;
  const int x = int(std::floor(left - margin)), y = int(std::floor(top - margin));
  const Rect bounds{x, y, int(std::ceil(right + margin)) - x, int(std::ceil(bottom + margin)) - y};
  const Rect physical = pixels(bounds, scale);
  if (physical.w <= 0 || physical.h <= 0) return true;
  if (physical.w > max_mask_side || physical.h > max_mask_side) return false;

  // Normalize to the destination origin and quantize subpixel phase. A
  // translated glyph can reuse its mask when it lands at the same phase.
  const bool cacheable = count <= cached_path_points;
  const int width = int(std::round(stroke * scale * path_precision));
  Key key{Shape::path, physical.w, physical.h, {width}};
  std::array<Point, cached_path_points> small;
  static thread_local std::vector<Point> large;
  if (!cacheable) large.resize(count);
  Point* local = cacheable ? small.data() : large.data();
  for (std::size_t i = 0; i < count; ++i) {
    const int px = int(std::round((points[i].x * scale - physical.x) * path_precision));
    const int py = int(std::round((points[i].y * scale - physical.y) * path_precision));
    local[i] = {double(px) / path_precision, double(py) / path_precision};
    if (cacheable) {
      key.parameters[1] = int(count);
      key.parameters[2 + 2*i] = px;
      key.parameters[3 + 2*i] = py;
    }
  }
  const Bytes& alpha = masks().get(key, cacheable, [&](int col, int row) {
    const Point point{col + 0.5, row + 0.5};
    double distance = segment_distance_squared(point, local[0], local[1]);
    for (std::size_t i = 2; i < count; ++i)
      distance = (std::min)(distance, segment_distance_squared(point, local[i - 1], local[i]));
    return coverage(std::sqrt(distance) - double(width) / (2 * path_precision));
  });
  composite(driver, bounds, key, alpha);
  return true;
}

bool line(Fl_Graphics_Driver& driver, Point from, Point to, double stroke) {
  const Point points[] = {from, to};
  return polyline(driver, points, 2, stroke);
}

} // namespace raster
} // namespace modern
