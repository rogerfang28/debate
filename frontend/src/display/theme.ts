// The reader's colour theme. A theme is only a set of colour tokens
// (styles/index.css: :root is "dark", the others are [data-theme] blocks);
// this keeps <html data-theme> set, the browser's copy of the choice, and the
// server's (setTheme_<name>, kept on the account; utils/Themes.h). The list
// here, the CSS blocks and Themes.h name the same themes, default first.
export const THEMES = ["dark", "light"] as const;
export type Theme = (typeof THEMES)[number];

const KEY = "debateTheme";
// The browser bar's colour, per theme (the page's --bg).
const BAR: Record<Theme, string> = { dark: "#111318", light: "#faf8f3" };
// What the toggle says it switches to.
export const LABEL: Record<Theme, string> = { dark: "Dark", light: "Light" };

export function isTheme(name: unknown): name is Theme {
  return typeof name === "string" && (THEMES as readonly string[]).includes(name);
}

export function currentTheme(): Theme {
  const t = document.documentElement.dataset.theme;
  return isTheme(t) ? t : THEMES[0];
}

export function nextTheme(): Theme {
  const i = THEMES.indexOf(currentTheme());
  return THEMES[(i + 1) % THEMES.length];
}

/** Show `name` now, and remember it in this browser. */
export function applyTheme(name: string): void {
  if (!isTheme(name)) return;
  if (name === THEMES[0]) delete document.documentElement.dataset.theme;
  else document.documentElement.dataset.theme = name;
  try {
    localStorage.setItem(KEY, name);
  } catch {
    // Private mode: the account still keeps it.
  }
  document.querySelector('meta[name="theme-color"]')?.setAttribute("content", BAR[name]);
  window.dispatchEvent(new Event("debate-theme"));
}
