# Modern scheme

`Fl::scheme("modern")` selects the Modern draw paths for existing FLTK widgets.
The regular FLTK build compiles these implementations into the library.
Language bindings use the same scheme selection and widget APIs.

- `design.H` and `design.cxx` contain shared geometry, palette lookup, and drawing primitives. Palette lookups use FLTK color roles so applications can supply different palettes.
- `theme.cxx` registers the Modern box painters and their metrics. `rounded.cxx` implements antialiased rounded geometry through the current graphics driver.
- Widget-specific `.inc` files are implementation fragments included at the corresponding member function or internal class hook. This gives the renderer access to the widget's existing layout and state without adding public members.

When merging upstream, preserve event handling and damage propagation at the
existing hooks. Update drawing and hit testing together when they share a
geometry helper, particularly for text fields and menu popups.

On Windows, build and run the `modern_paint` test to check redraws and popup
corners.
