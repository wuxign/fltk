// This file is distributed under the terms in the FLTK COPYING file.

#include "design.H"
#include <FL/Fl_Graphics_Driver.H>
#include <algorithm>
#include <cmath>
#include <vector>
#include <FL/Fl_RGB_Image.H>

namespace modern {

// Keep solid regions on the normal rectangle path. Only the corners require
// alpha masks, so the amount of raster work does not depend on panel size.
void smooth_round_box(Fl_Graphics_Driver& driver, bool fill,
                      int x, int y, int w, int h, int radius) {
  const int r = (std::min)(radius, (std::min)(w, h) / 2);
  if (r <= 0) {
    if (fill) driver.rectf(x, y, w, h);
    else driver.rect(x, y, w, h);
    return;
  }

  if (w > 2 * r) {
    driver.rectf(x + r, y, w - 2 * r, fill ? h : 1);
    if (!fill && h > 1) driver.rectf(x + r, y + h - 1, w - 2 * r, 1);
  }
  if (h > 2 * r) {
    const int edge = fill ? r : 1;
    driver.rectf(x, y + r, edge, h - 2 * r);
    driver.rectf(x + w - edge, y + r, edge, h - 2 * r);
  }

  uchar red, green, blue;
  Fl::get_color(driver.color(), red, green, blue);
  const size_t stride = static_cast<size_t>(r) * 4;
  std::vector<uchar> corners(stride * r * 4);
  for (int cy = 0; cy < r; ++cy) {
    for (int cx = 0; cx < r; ++cx) {
      const double distance = std::hypot(r - cx - 0.5, r - cy - 0.5);
      const auto coverage = [distance](double edge) {
        return (std::max)(0., (std::min)(1., edge + 0.5 - distance));
      };
      const double opacity = coverage(r) - (fill ? 0 : coverage(r - 1));
      const uchar alpha = static_cast<uchar>(opacity * 255 + 0.5);
      for (int corner = 0; corner < 4; ++corner) {
        const int row = corner & 2 ? r - 1 - cy : cy;
        const int column = corner & 1 ? r - 1 - cx : cx;
        uchar* pixel = corners.data() + (corner * r + row) * stride + column * 4;
        pixel[0] = red;
        pixel[1] = green;
        pixel[2] = blue;
        pixel[3] = alpha;
      }
    }
  }
  for (int corner = 0; corner < 4; ++corner) {
    Fl_RGB_Image tile(corners.data() + corner * stride * r, r, r, 4);
    tile.draw(x + (corner & 1 ? w - r : 0), y + (corner & 2 ? h - r : 0));
  }
}

} // namespace modern
