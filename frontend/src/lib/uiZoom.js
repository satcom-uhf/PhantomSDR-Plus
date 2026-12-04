// Desktop page scaled to fit windows narrower than its 1380 px layout.
//
// Between 640 px and 1380 px of usable width the desktop page is not
// reflowed: App.svelte sets CSS zoom = width / 1380 on #desk-zoom and adds
// html.desk-scaled, which re-applies the (min-width: 1380px) rules, so the
// page looks exactly like the desktop, only smaller. The md:/lg: utilities
// are kept on by postcss-desk-scaled.cjs, and App.svelte's tablet
// (max-width) rules are written to skip html.desk-scaled.
//
// Under CSS zoom, getBoundingClientRect() and event.clientX/Y are in screen
// (visual) pixels, but a CSS length written inside the zoomed subtree is
// multiplied by the zoom. Ratios such as (clientX - rect.left) / rect.width
// stay correct; a pixel value written back as style left/top/width must be
// divided by uiZoom(). Outside the 640-1379 px range uiZoom() is 1.

export const DESK_WIDTH = 1380;
export const DESK_SCALE_MIN = 640;

let zoom = 1;

export function uiZoom() {
  return zoom;
}

export function setUiZoom(z) {
  zoom = z > 0 && Number.isFinite(z) ? z : 1;
}

// Zoom for a given usable width: 1 at and above 1380 px and below 640 px
// (the phone layout takes over there).
export function zoomForWidth(width) {
  if (!(width >= DESK_SCALE_MIN) || width >= DESK_WIDTH) return 1;
  return width / DESK_WIDTH;
}
