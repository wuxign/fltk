// This file is distributed under the terms in the FLTK COPYING file.

    h(itemheight * numitems + 2 * modern::popup_padding);
    const int below = ty + Hp + modern::popup_gap;
    const int above = ty - h() - modern::popup_gap;
    Y = below;
    if (below + h() > scr_y + scr_h && ty - scr_y > scr_y + scr_h - below)
      Y = above < scr_y ? scr_y : above;
