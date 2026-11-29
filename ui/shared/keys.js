// Key names for keyCombo settings. Stored names are canonical and the same on
// every system (Ctrl, Shift, Alt, Cmd, A to Z, 0 to 9, F1 to F24, Space, ...);
// shown names follow the system: on macOS Ctrl is Control and Alt is Option.

export const MODIFIERS = Object.freeze(["Ctrl", "Shift", "Alt", "Cmd"]);

const BY_CODE = {
  Space: "Space", Enter: "Enter", NumpadEnter: "Enter", Tab: "Tab", Backspace: "Backspace",
  Delete: "Delete", Insert: "Insert", Home: "Home", End: "End", PageUp: "PageUp", PageDown: "PageDown",
  ArrowUp: "Up", ArrowDown: "Down", ArrowLeft: "Left", ArrowRight: "Right",
  Comma: ",", Period: ".", Slash: "/", Semicolon: ";", Quote: "'", BracketLeft: "[", BracketRight: "]",
  Backslash: "\\", Minus: "-", Equal: "=", Backquote: "`", Escape: "Escape",
};

const MAC_NAMES = { Ctrl: "Control", Alt: "Option", Cmd: "Command" };

export function isModifier(name) {
  return MODIFIERS.includes(name);
}

// The canonical name for a keyboard event, or null for a key a combo cannot
// hold (the Windows key, keys with no layout-independent name). platform is
// "windows" or "macos".
export function canonicalKey(event, platform) {
  const { key, code } = event;
  if (key === "Control" || code === "ControlLeft" || code === "ControlRight") return "Ctrl";
  if (key === "Shift" || code === "ShiftLeft" || code === "ShiftRight") return "Shift";
  if (key === "Alt" || code === "AltLeft" || code === "AltRight") return "Alt";
  if (key === "Meta" || code === "MetaLeft" || code === "MetaRight" || key === "OS") {
    return platform === "macos" ? "Cmd" : null; // the system owns the Windows key
  }
  if (typeof code === "string") {
    let m = /^Key([A-Z])$/.exec(code);
    if (m) return m[1];
    m = /^(?:Digit|Numpad)([0-9])$/.exec(code);
    if (m) return m[1];
    m = /^F([1-9]|1[0-9]|2[0-4])$/.exec(code);
    if (m) return `F${m[1]}`;
    if (BY_CODE[code]) return BY_CODE[code];
  }
  return null;
}

export function displayName(name, platform) {
  return platform === "macos" && MAC_NAMES[name] ? MAC_NAMES[name] : name;
}

// Keys in the order they were pressed, joined as "Shift + Ctrl".
export function formatCombo(keys, platform) {
  return (keys || []).map((k) => displayName(k, platform)).join(" + ");
}

// Matching ignores order: the same set of keys is the same combo.
export function sameCombo(a, b) {
  if (!Array.isArray(a) || !Array.isArray(b) || a.length !== b.length) return false;
  const set = new Set(a);
  return set.size === a.length && b.every((k) => set.has(k));
}

// A key-capture box's rules, without the DOM. keydown and keyup take a
// KeyboardEvent (or { key, code, repeat }) and return what the box does:
//   { action: "none" | "commit" | "cancel" | "clear", keys, message }
// Keys collect in the order pressed; the combo is committed when every key
// is released, or on Enter. Esc cancels, Backspace clears. modifiersOnly
// refuses other keys; requireKey waits for one key besides the modifiers,
// and a second such key replaces the first.
export function createKeyCapture({ platform = "windows", modifiersOnly = false, requireKey = false } = {}) {
  let keys = [];
  const held = new Set();
  const nonModifiers = () => keys.filter((k) => !isModifier(k));
  const result = (action, message = "") => ({ action, keys: [...keys], message });

  function reset() {
    keys = [];
    held.clear();
  }

  function complete() {
    if (!keys.length) return result("none");
    if (requireKey && nonModifiers().length !== 1) {
      reset();
      return result("none", "Add a key besides the modifiers");
    }
    const done = result("commit");
    reset();
    return done;
  }

  function keydown(event) {
    if (event.repeat) return result("none");
    if (event.code === "Escape" || event.key === "Escape") {
      reset();
      return result("cancel");
    }
    if ((event.code === "Backspace" || event.key === "Backspace") && !held.size) {
      reset();
      return modifiersOnly ? result("none") : result("clear");
    }
    if ((event.code === "Enter" || event.code === "NumpadEnter") && keys.length) {
      return complete();
    }
    const name = canonicalKey(event, platform);
    if (!name) {
      const windowsKey = event.key === "Meta" || event.key === "OS" || /^Meta/.test(event.code || "");
      return result("none", windowsKey ? "The Windows key belongs to the system" : "That key cannot be used here");
    }
    held.add(name);
    if (isModifier(name)) {
      if (!keys.includes(name)) keys.push(name);
      return result("none");
    }
    if (modifiersOnly) {
      held.delete(name);
      return result("none", "Modifier keys only");
    }
    keys = keys.filter((k) => isModifier(k));
    keys.push(name);
    return result("none");
  }

  function keyup(event) {
    const name = canonicalKey(event, platform);
    if (name) held.delete(name);
    if (held.size) return result("none");
    return complete();
  }

  return { keydown, keyup, reset, get keys() { return [...keys]; } };
}
