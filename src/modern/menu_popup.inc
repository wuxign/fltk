// This file is distributed under the terms in the FLTK COPYING file.

    const Fl_Color surface = popup_surface();
    // A native popup has its own backing store. Prime it before AA so edge
    // pixels inside the shaped region never blend against unpainted black.
    if (Fl_Display_Device::display_device()->is_current()) {
      fl_color(surface);
      fl_rectf(0, 0, w(), h());
    }
    modern::surface(0, 0, w(), h(), surface, modern::outline(surface, 0.24f), modern::panel_radius);
    int row = 0;
    for (const Fl_Menu_Item* item = menu->first(); item->text; item = item->next())
      drawentry(item, row++, 0);
    drawn_selected = selected;
