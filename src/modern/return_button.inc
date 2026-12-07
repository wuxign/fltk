// This file is distributed under the terms in the FLTK COPYING file.

    const int mid = y() + h() / 2 + 2;
    const int left = x() + w() - dx - W / 2 - 7;
    fl_color(active_r() ? labelcolor() : fl_inactive(labelcolor()));
    if (W >= 16 && h() >= 16) {
      const double x = left, y = mid;
      const modern::raster::Point shaft[] = {{x + 13, y - 7}, {x + 13, y}, {x, y}};
      const modern::raster::Point tip[] = {{x + 4, y - 4}, {x, y}, {x + 4, y + 4}};
      modern::stroke_path(shaft, 3, 2);
      modern::stroke_path(tip, 3, 2);
    }
