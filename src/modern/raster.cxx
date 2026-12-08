// This file is distributed under the terms in the FLTK COPYING file.

#include "raster.H"
#include <FL/Fl.H>
#include <FL/Fl_Graphics_Driver.H>
#include <FL/Fl_RGB_Image.H>
#include <FL/fl_draw.H>
#include <FL/fl_config.h>
#if defined(FLTK_USE_CAIRO)
#include "../drivers/Cairo/Fl_Cairo_Graphics_Driver.H"
#elif defined(__APPLE__) && !defined(FLTK_USE_X11)
#include <ApplicationServices/ApplicationServices.h>
#endif
#include <algorithm>
#include <array>
#include <cmath>
#include <list>
#include <limits>
#include <vector>

namespace modern {
namespace raster {
namespace {

struct Rect { int x, y, w, h; };

enum class Shape { corner, rounded_stroke, ellipse, arc, path };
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

constexpr int tile_side = 256;
constexpr std::size_t max_visible_pixels = 16 * 1024 * 1024;
constexpr int max_cache_mask_bytes = 16 * 1024;
constexpr int path_precision = 64;
constexpr int edge_samples = 8;
constexpr double pixel_half_diagonal = 0.7071067811865476;
constexpr std::size_t cached_path_points = 8;
constexpr std::size_t max_path_points = 256;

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

bool valid_bounds(const Rect& bounds, float scale) {
  constexpr double safe_limit = (std::numeric_limits<int>::max)() / 4.0;
  const double right = double(bounds.x) + bounds.w, bottom = double(bounds.y) + bounds.h;
  const double endpoint = (std::max)({std::abs(double(bounds.x)), std::abs(double(bounds.y)),
                                      std::abs(right), std::abs(bottom)});
  return scale >= 1.0f / 64 && scale <= 64 && endpoint * (std::max)(1.0f, scale) < safe_limit;
}

float raster_scale(Fl_Graphics_Driver& driver) {
#if defined(FLTK_USE_CAIRO)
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

double clamp_unit(double value) {
  return (std::max)(0.0, (std::min)(1.0, value));
}

// Integrate horizontal coverage along an ellipse edge. Pixels entirely
// inside or outside skip the integration, including large solid interiors.
double oval_coverage(double x, double y, double rx, double ry) {
  if (rx <= 0 || ry <= 0) return 0;
  x = std::abs(x);
  y = std::abs(y);
  const auto inside = [rx, ry](double dx, double dy) {
    const double nx = dx / rx, ny = dy / ry;
    return nx * nx + ny * ny <= 1;
  };
  if (inside(x + 0.5, y + 0.5)) return 1;
  if (!inside((std::max)(0.0, x - 0.5), (std::max)(0.0, y - 0.5))) return 0;
  const double top = (std::max)(-ry, y - 0.5);
  const double bottom = (std::min)(ry, y + 0.5);
  if (bottom <= top) return 0;
  const double step = (bottom - top) / edge_samples;
  double sum = 0;
  for (int i = 0; i < edge_samples; ++i) {
    const double ny = (top + (i + 0.5) * step) / ry;
    const double limit = rx * std::sqrt((std::max)(0.0, 1 - ny * ny));
    sum += (std::max)(0.0, (std::min)(limit, x + 0.5) - (std::max)(-limit, x - 0.5));
  }
  return clamp_unit(sum * step);
}

double rounded_coverage(double x, double y, double w, double h, double radius) {
  if (w <= 0 || h <= 0) return 0;
  const double half_w = w / 2, half_h = h / 2;
  radius = (std::min)({radius, half_w, half_h});
  x = std::abs(x);
  y = std::abs(y);
  const auto extent = [=](double row) {
    if (row > half_h) return 0.0;
    if (radius <= 0 || row <= half_h - radius) return half_w;
    const double dy = (row - half_h + radius) / radius;
    return half_w - radius + radius * std::sqrt((std::max)(0.0, 1 - dy * dy));
  };
  const double top = (std::max)(-half_h, y - 0.5);
  const double bottom = (std::min)(half_h, y + 0.5);
  const double closest = (std::max)(0.0, y - 0.5);
  if (bottom <= top || x - 0.5 >= extent(closest)) return 0;
  if (bottom - top == 1 && x + 0.5 <= extent(y + 0.5)) return 1;
  const double step = (bottom - top) / edge_samples;
  double sum = 0;
  for (int i = 0; i < edge_samples; ++i) {
    const double limit = extent(std::abs(top + (i + 0.5) * step));
    sum += (std::max)(0.0, (std::min)(limit, x + 0.5) - (std::max)(-limit, x - 0.5));
  }
  return clamp_unit(sum * step);
}

// Signed distance cheaply classifies pixels away from an edge. Sampling
// the actual shape at the edge preserves coverage for strokes below 1 px.
template<class Distance>
double stroke_coverage(double x, double y, const Distance& distance) {
  const double center = distance(x, y);
  if (center <= -pixel_half_diagonal) return 1;
  if (center >= pixel_half_diagonal) return 0;
  int covered = 0;
  for (int row = 0; row < edge_samples; ++row)
    for (int column = 0; column < edge_samples; ++column)
      covered += distance(x - 0.5 + (column + 0.5) / edge_samples,
                          y - 0.5 + (row + 0.5) / edge_samples) <= 0;
  return double(covered) / (edge_samples * edge_samples);
}

void composite(Fl_Graphics_Driver& driver, const Rect& destination, const Key& key,
               const Bytes& alpha, bool flip_x, bool flip_y) {
  if (std::none_of(alpha.begin(), alpha.end(), [](uchar a) { return a != 0; })) return;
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
    const uchar* mask_row = alpha.data() + std::size_t(flip_y ? key.h - 1 - y : y) * key.w;
    for (int x = 0; x < key.w; ++x) {
      row[4*x] = red;
      row[4*x + 1] = green;
      row[4*x + 2] = blue;
      row[4*x + 3] = mask_row[flip_x ? key.w - 1 - x : x];
    }
    std::fill(row + 4*key.w, row + 4*stride, 0);
  }
  std::fill(rgba.begin() + std::size_t(key.h) * stride * 4, rgba.end(), 0);
  Fl_RGB_Image image(rgba.data(), stride, height, 4);
  image.scale(logical_w, logical_h, 0, 1);
  image.draw(destination.x, destination.y);
}

Rect clipped_bounds(const Rect& bounds) {
  Rect visible{};
  fl_clip_box(bounds.x, bounds.y, bounds.w, bounds.h, visible.x, visible.y, visible.w, visible.h);
  return visible;
}

bool within_budget(const Rect& bounds, float scale, std::size_t limit = max_visible_pixels) {
  const Rect physical = pixels(bounds, scale);
  if (physical.w <= 0 || physical.h <= 0 || std::size_t(physical.w) <= limit / physical.h)
    return true;
  const Rect visible = pixels(clipped_bounds(bounds), scale);
  return visible.w <= 0 || visible.h <= 0 || std::size_t(visible.w) <= limit / visible.h;
}

template<class Sample>
void paint_mask(Fl_Graphics_Driver& driver, const Rect& bounds, const Rect& physical,
                float scale, const Key& key, bool cacheable, const Sample& sample,
                bool flip_x = false, bool flip_y = false) {
  if (physical.w <= 0 || physical.h <= 0) return;
  const bool small = physical.w <= tile_side && physical.h <= tile_side;
  const bool reusable = small && cacheable && std::size_t(physical.w) * physical.h <= max_cache_mask_bytes;
  if (reusable) {
    if (!fl_not_clipped(bounds.x, bounds.y, bounds.w, bounds.h)) return;
    const Bytes& alpha = masks().get(key, true, sample);
    composite(driver, bounds, key, alpha, flip_x, flip_y);
    return;
  }

  const Rect clip = clipped_bounds(bounds);
  if (clip.w <= 0 || clip.h <= 0) return;
  if (small && clip.x == bounds.x && clip.y == bounds.y && clip.w == bounds.w && clip.h == bounds.h) {
    const Bytes& alpha = masks().get(key, false, sample);
    composite(driver, bounds, key, alpha, flip_x, flip_y);
    return;
  }

  // Cut on logical edges and derive both physical edges from the same
  // mapping as the whole shape. This keeps adjacent tiles pixel-aligned.
  const int step = int((std::max)(1.0, (std::min)(double((std::max)(clip.w, clip.h)),
                                                 tile_side / double(scale))));
  for (int y = 0; y < clip.h; y += step) {
    for (int x = 0; x < clip.w; x += step) {
      const Rect tile{clip.x + x, clip.y + y, (std::min)(step, clip.w - x), (std::min)(step, clip.h - y)};
      const Rect area = pixels(tile, scale);
      if (area.w <= 0 || area.h <= 0) continue;
      const Key tile_key{key.shape, area.w, area.h, {}};
      const Bytes& alpha = masks().get(tile_key, false, [&](int col, int row) {
        const int px = area.x - physical.x + col, py = area.y - physical.y + row;
        return sample(flip_x ? physical.w - 1 - px : px, flip_y ? physical.h - 1 - py : py);
      });
      composite(driver, tile, tile_key, alpha, false, false);
    }
  }
}

void draw_corner(Fl_Graphics_Driver& driver, const Rect& tile, bool right, bool bottom,
                 int stroke, float scale) {
  const Rect physical = pixels(tile, scale);
  if (physical.w <= 0 || physical.h <= 0) return;
  const int inset_x = right ? edge(tile.x + tile.w, scale) - edge(tile.x + tile.w - stroke, scale)
                            : edge(tile.x + stroke, scale) - physical.x;
  const int inset_y = bottom ? edge(tile.y + tile.h, scale) - edge(tile.y + tile.h - stroke, scale)
                             : edge(tile.y + stroke, scale) - physical.y;
  // The stroke flag is independent of the snapped insets. Both insets
  // can be zero below 100% zoom, but a zero-width ring is still not a fill.
  const Key key{Shape::corner, physical.w, physical.h, {stroke != 0, inset_x, inset_y}};
  paint_mask(driver, tile, physical, scale, key, true, [&](int x, int y) {
    const double dx = x + 0.5;
    const double dy = y + 0.5;
    const double outer = oval_coverage(dx, dy, key.w, key.h);
    const double inner = stroke ? oval_coverage(dx, dy, key.w - inset_x, key.h - inset_y) : 0;
    return (std::max)(0.0, outer - inner);
  }, !right, !bottom);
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
  const float scale = raster_scale(driver);
  if (!valid_bounds({x, y, w, h}, scale)) return false;
  stroke = (std::max)(0, stroke);
  const int min_side = (std::min)(w, h);
  const int r = (std::min)(radius, min_side / 2);
  if (stroke >= min_side - stroke) stroke = 0;
  if (stroke && scale != std::floor(scale)) {
    // Snapping both edges of a one-unit border can collapse a side at
    // downscale. Integrate the fractional inset over the entire ring.
    const Rect bounds{x, y, w, h};
    const Rect physical = pixels(bounds, scale);
    if (!within_budget(bounds, scale)) return false;
    constexpr double precision = 64;
    const double radius_px = std::round((std::max)(0, r) * scale * precision);
    const double stroke_px = std::round(stroke * scale * precision);
    const bool cacheable = physical.w <= tile_side && physical.h <= tile_side;
    const Key key{Shape::rounded_stroke, physical.w, physical.h,
                  {cacheable ? int(radius_px) : 0, cacheable ? int(stroke_px) : 0}};
    const double outer_radius = radius_px / precision, inset = stroke_px / precision;
    const double inner_radius = (std::max)(0.0, outer_radius - inset);
    paint_mask(driver, bounds, physical, scale, key, cacheable, [&](int col, int row) {
      const double px = col + 0.5 - physical.w / 2.0, py = row + 0.5 - physical.h / 2.0;
      const double outer = rounded_coverage(px, py, physical.w, physical.h, outer_radius);
      const double inner = rounded_coverage(px, py, physical.w - 2 * inset,
                                            physical.h - 2 * inset, inner_radius);
      return clamp_unit(outer - inner);
    });
    return true;
  }
  if (r <= 0) {
    if (!stroke) driver.rectf(x, y, w, h);
    else {
      driver.rectf(x, y, w, stroke);
      driver.rectf(x, y + h - stroke, w, stroke);
      driver.rectf(x, y + stroke, stroke, h - 2 * stroke);
      driver.rectf(x + w - stroke, y + stroke, stroke, h - 2 * stroke);
    }
    return true;
  }
  if (r * double(scale) > tile_side && !within_budget({x, y, w, h}, scale)) return false;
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
                right, bottom, stroke >= r ? 0 : stroke, scale);
  }
  return true;
}

bool ellipse(Fl_Graphics_Driver& driver, int x, int y, int w, int h, int stroke) {
  if (w <= 0 || h <= 0) return true;
  if (!supports_masks(driver)) return false;
  const Rect bounds{x, y, w, h};
  const float scale = raster_scale(driver);
  if (!valid_bounds(bounds, scale)) return false;
  const Rect outer = pixels(bounds, scale);
  if (outer.w <= 0 || outer.h <= 0) return true;
  if (!within_budget(bounds, scale)) return false;
  stroke = (std::max)(0, stroke);
  const int inset = (std::min)(stroke, (std::min)(w, h) / 2 + 1);
  const Rect inner = pixels({x + inset, y + inset, w - 2*inset, h - 2*inset}, scale);
  const int inner_x = inner.x - outer.x, inner_y = inner.y - outer.y;
  const Key key{Shape::ellipse, outer.w, outer.h, {stroke != 0, inner_x, inner_y, inner.w, inner.h}};
  paint_mask(driver, bounds, outer, scale, key, true, [&](int col, int row) {
    const double px = col + 0.5, py = row + 0.5;
    const double outer_alpha = oval_coverage(px - outer.w/2.0, py - outer.h/2.0,
                                             outer.w/2.0, outer.h/2.0);
    if (!stroke) return outer_alpha;
    const double inner_alpha = oval_coverage(px - inner_x - inner.w/2.0, py - inner_y - inner.h/2.0,
                                             inner.w/2.0, inner.h/2.0);
    return (std::max)(0.0, outer_alpha - inner_alpha);
  });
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
  if (!valid_bounds(bounds, scale) || !std::isfinite(first) || !std::isfinite(last)) return false;
  const Rect outer = pixels(bounds, scale);
  if (outer.w <= 0 || outer.h <= 0) return true;
  if (!within_budget(bounds, scale)) return false;
  constexpr double turn = 6.283185307179586;
  constexpr int angle_units = 360 * 64;
  int start = int(std::round(std::fmod(first, 360.0) * 64)) % angle_units;
  if (start < 0) start += angle_units;
  const int sweep = int(std::round((last - first) * 64));
  if (sweep >= angle_units) return circle(driver, x, y, diameter, stroke);
  const double thickness = std::round(double((std::min)(stroke, diameter)) * scale * path_precision);
  const bool can_cache = cacheable && outer.w <= tile_side && outer.h <= tile_side;
  const Key key{Shape::arc, outer.w, outer.h, {start, sweep, can_cache ? int(thickness) : 0}};
  const double a = start * turn / angle_units;
  const double span = sweep * turn / angle_units;
  const double cx = outer.w / 2.0, cy = outer.h / 2.0;
  const double half_stroke = (std::min)({cx, cy, double(thickness) / (2 * path_precision)});
  const double outer_radius = (std::min)(cx, cy);
  const double radius = outer_radius - half_stroke;
  const double sx = outer_radius / cx, sy = outer_radius / cy;
  const Point from{std::cos(a), std::sin(a)};
  const Point to{std::cos(a + span), std::sin(a + span)};
  const bool wide = sweep > angle_units / 2;
  const auto distance = [&](double x, double y) {
    const double dx = (x - cx) * sx, dy = (cy - y) * sy;
    const double radial = std::abs(std::sqrt(dx * dx + dy * dy) - radius);
    if (radial >= half_stroke + pixel_half_diagonal) return radial - half_stroke;
    const bool after_start = from.x * dy >= from.y * dx;
    const bool before_end = dx * to.y >= dy * to.x;
    if (sweep != 0 && (wide ? after_start || before_end : after_start && before_end))
      return radial - half_stroke;
    const double fx = dx - radius * from.x, fy = dy - radius * from.y;
    const double tx = dx - radius * to.x, ty = dy - radius * to.y;
    return std::sqrt((std::min)(fx * fx + fy * fy, tx * tx + ty * ty)) - half_stroke;
  };
  paint_mask(driver, bounds, outer, scale, key, can_cache, [&](int col, int row) {
    return stroke_coverage(col + 0.5, row + 0.5, distance);
  });
  return true;
}

bool polyline(Fl_Graphics_Driver& driver, const Point* points, std::size_t count, double stroke) {
  if (count < 2 || stroke <= 0) return true;
  if (count > max_path_points || !supports_masks(driver)) return false;
  const float scale = raster_scale(driver);
  if (!std::isfinite(scale) || scale <= 0) return false;
  double left = points[0].x, top = points[0].y, right = left, bottom = top;
  for (std::size_t i = 1; i < count; ++i) {
    left = (std::min)(left, points[i].x);
    top = (std::min)(top, points[i].y);
    right = (std::max)(right, points[i].x);
    bottom = (std::max)(bottom, points[i].y);
  }
  const double margin = stroke/2 + 1/scale;
  constexpr double safe_limit = (std::numeric_limits<int>::max)() / 4.0;
  const double endpoint = (std::max)({std::abs(left), std::abs(right), std::abs(top), std::abs(bottom)});
  if (!(endpoint + margin < safe_limit)) return false;
  const int x = int(std::floor(left - margin)), y = int(std::floor(top - margin));
  const Rect bounds{x, y, int(std::ceil(right + margin)) - x, int(std::ceil(bottom + margin)) - y};
  if (!valid_bounds(bounds, scale)) return false;
  const Rect physical = pixels(bounds, scale);
  if (physical.w <= 0 || physical.h <= 0) return true;
  if (!within_budget(bounds, scale, max_visible_pixels / (count - 1))) return false;

  // Normalize to the destination origin and quantize subpixel phase. A
  // translated glyph can reuse its mask when it lands at the same phase.
  const bool cacheable = count <= cached_path_points &&
                         physical.w <= tile_side && physical.h <= tile_side;
  const double width = std::round(stroke * scale * path_precision);
  Key key{Shape::path, physical.w, physical.h, {}};
  if (cacheable) key.parameters[0] = int(width);
  std::array<Point, max_path_points> local;
  for (std::size_t i = 0; i < count; ++i) {
    const double px = std::round((points[i].x * scale - physical.x) * path_precision);
    const double py = std::round((points[i].y * scale - physical.y) * path_precision);
    local[i] = {px / path_precision, py / path_precision};
    if (cacheable) {
      key.parameters[1] = int(count);
      key.parameters[2 + 2*i] = int(px);
      key.parameters[3 + 2*i] = int(py);
    }
  }
  const double half = width / (2 * path_precision);
  const auto distance = [&](double x, double y) {
    const Point point{x, y};
    double distance = segment_distance_squared(point, local[0], local[1]);
    for (std::size_t i = 2; i < count; ++i)
      distance = (std::min)(distance, segment_distance_squared(point, local[i - 1], local[i]));
    return std::sqrt(distance) - half;
  };
  const Point a = local[0], b = local[1];
  paint_mask(driver, bounds, physical, scale, key, cacheable, [&](int col, int row) {
    // Integrate the rectangular part of a straight, axis-aligned stroke
    // exactly. This keeps hairlines stable even between sample rows.
    if (count == 2 && a.y == b.y && col >= (std::min)(a.x, b.x) && col + 1 <= (std::max)(a.x, b.x))
      return clamp_unit((std::min)(row + 1.0, a.y + half) - (std::max)(double(row), a.y - half));
    if (count == 2 && a.x == b.x && row >= (std::min)(a.y, b.y) && row + 1 <= (std::max)(a.y, b.y))
      return clamp_unit((std::min)(col + 1.0, a.x + half) - (std::max)(double(col), a.x - half));
    return stroke_coverage(col + 0.5, row + 0.5, distance);
  });
  return true;
}

bool line(Fl_Graphics_Driver& driver, Point from, Point to, double stroke) {
  const Point points[] = {from, to};
  return polyline(driver, points, 2, stroke);
}

} // namespace raster
} // namespace modern
