// Light or dark, following Illustrator's interface brightness unless the
// person picked one in General settings.

import { THEME_CHANGED, addEventListener, hostEnvironment } from "../cep.js";

// appSkinInfo.panelBackgroundColor.color is {red, green, blue} in 0 to 255.
export function panelColor(skinInfo) {
  const c = skinInfo && skinInfo.panelBackgroundColor && skinInfo.panelBackgroundColor.color;
  if (!c || typeof c.red !== "number") return null;
  return { r: c.red, g: c.green, b: c.blue };
}

// Relative luminance (WCAG) of an {r, g, b} color.
export function luminance({ r, g, b }) {
  const channel = (v) => {
    const s = v / 255;
    return s <= 0.03928 ? s / 12.92 : ((s + 0.055) / 1.055) ** 2.4;
  };
  return 0.2126 * channel(r) + 0.7152 * channel(g) + 0.0722 * channel(b);
}

export function resolveTheme(preference, skinInfo) {
  if (preference === "light" || preference === "dark") return preference;
  const color = panelColor(skinInfo);
  if (!color) return "dark"; // Illustrator's default interface is dark
  return luminance(color) < 0.18 ? "dark" : "light";
}

export function applyTheme(doc, theme, skinInfo) {
  const root = doc.documentElement;
  root.dataset.theme = theme;
  const color = panelColor(skinInfo);
  if (color) root.style.setProperty("--host-panel", `rgb(${color.r}, ${color.g}, ${color.b})`);
}

// Applies the theme now and whenever Illustrator's brightness changes.
// getPreference() returns the core setting: followIllustrator, light or dark.
export function followHostTheme(native, doc, getPreference) {
  const update = () => {
    const env = hostEnvironment(native);
    const skin = env ? env.appSkinInfo : null;
    applyTheme(doc, resolveTheme(getPreference(), skin), skin);
  };
  update();
  const stop = addEventListener(native, THEME_CHANGED, update);
  return { update, stop };
}
