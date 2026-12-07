// This file is distributed under the terms in the FLTK COPYING file.

    popup_radius = (std::min)(modern::panel_radius, (std::min)(w(), h()) / 2);
    const int stride = (w() + 7) / 8;
    popup_mask.assign(static_cast<size_t>(stride) * h(), 255);
    for (int row = 0; row < popup_radius; ++row) {
      for (int column = 0; column < popup_radius; ++column) {
        const double dx = popup_radius - column - 0.5;
        const double dy = popup_radius - row - 0.5;
        if (dx * dx + dy * dy <= popup_radius * popup_radius) continue;
        for (int edge : {row, h() - 1 - row}) {
          for (int side : {column, w() - 1 - column})
            popup_mask[edge * stride + side / 8] &= ~(1 << (side % 8));
        }
      }
    }
    popup_shape.reset(new Fl_Bitmap(popup_mask.data(), w(), h()));
    shape(*popup_shape);
