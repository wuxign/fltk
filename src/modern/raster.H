// This file is distributed under the terms in the FLTK COPYING file.

#ifndef FLTK_MODERN_RASTER_H
#define FLTK_MODERN_RASTER_H

#include <cstddef>

class Fl_Graphics_Driver;

namespace modern {
namespace raster {

// Drawing coordinates and stroke widths are in FLTK units. Strokes on
// closed shapes are inset. Line paths have round caps and joins.
struct Point { double x, y; };

bool rounded_rect(Fl_Graphics_Driver&, int x, int y, int w, int h, int radius, int stroke = 0);
bool ellipse(Fl_Graphics_Driver&, int x, int y, int w, int h, int stroke = 0);
bool circle(Fl_Graphics_Driver&, int x, int y, int diameter, int stroke = 0);
bool arc(Fl_Graphics_Driver&, int x, int y, int diameter, double first, double last,
         int stroke, bool cacheable);
bool polyline(Fl_Graphics_Driver&, const Point*, std::size_t count, double stroke);
bool line(Fl_Graphics_Driver&, Point from, Point to, double stroke);

struct CacheStats {
  std::size_t entries, bytes, hits, misses;
};
CacheStats cache_stats();
constexpr std::size_t cache_entry_limit = 64;
constexpr std::size_t cache_byte_limit = 256 * 1024;

} // namespace raster
} // namespace modern
#endif
