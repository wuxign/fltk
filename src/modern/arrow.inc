// This file is distributed under the terms in the FLTK COPYING file.

    const int size = (std::min)(4, (std::min)(r.w(), r.h()) / 2 - 1);
    modern::chevron(r.x() + r.w() / 2, r.y() + r.h() / 2, o, col, size);
    return 1;
