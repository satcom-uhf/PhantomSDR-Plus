// PostCSS plugin, runs after Tailwind.
//
// Windows 640-1379 px wide get the desktop page zoomed to fit (src/lib/uiZoom.js,
// html.desk-scaled). Media queries still see the real, narrower window, so the
// md: (768 px) and lg: (1024 px) utilities would switch off. This copies every
// md:/lg: rule out of its media query under `html.desk-scaled`, so the zoomed
// page keeps them whatever the window width. xl: is handled in App.svelte.

const SCREENS = /^\(min-width:\s*(768|1024)px\)$/;

module.exports = () => ({
  postcssPlugin: "desk-scaled",
  OnceExit(root) {
    const copies = [];
    root.walkAtRules("media", (at) => {
      if (!SCREENS.test(at.params.trim())) return;
      at.each((node) => {
        if (node.type !== "rule") return;
        if (!/\.(md|lg)\\:/.test(node.selector)) return;
        const c = node.clone();
        c.selectors = node.selectors.map((s) => "html.desk-scaled " + s);
        copies.push(c);
      });
    });
    copies.forEach((c) => root.append(c));
  },
});
module.exports.postcss = true;
