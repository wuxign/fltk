# Modern scheme

`Fl::scheme("modern")` selects the Modern draw paths for existing FLTK widgets.
The regular FLTK build compiles these implementations into the library.
Language bindings use the same scheme selection and widget APIs.

- `design.H` and `design.cxx` contain shared geometry, palette lookup, and drawing primitives. Palette lookups use FLTK color roles so applications can supply different palettes.
- `theme.cxx` registers the Modern box painters and their metrics. `rounded.cxx` implements antialiased rounded geometry through the current graphics driver.
- Widget-specific `.inc` files are implementation fragments included at the corresponding member function or internal class hook. This gives the renderer access to the widget's existing layout and state without adding public members.

`raster.H` is the internal interface for filled and stroked rounded
rectangles, circles, ellipses, round-ended arcs, and line paths. It accepts
FLTK coordinates and uses the active drawing surface's scale to generate
pixel coverage. Callers keep the existing driver drawing as a fallback.
Rounded rectangles draw their solid regions directly and rasterize their
corners. Each drawing thread keeps up to 64 recently used masks, limited
to 256 KiB of alpha data, and reuses scratch buffers for tinting and
bypassing the cache. Color is applied during composition so masks can
be reused across palettes.
The dial caches its static track and bypasses the cache for changing
value arcs so dragging does not evict frequently used control masks.

When merging upstream, preserve event handling and damage propagation at the
existing hooks. Update drawing and hit testing together when they share a
geometry helper, particularly for text fields and menu popups.

`modern_paint` checks redraws and popup corners on Windows.
`modern_raster` checks coverage, fractional scaling, clipping, cache
reuse, and classic-scheme isolation on Windows, Xlib with XRender, and
Wayland.
Pass an output prefix to the `modern_raster` executable to save the
rendered samples as PPM images.
