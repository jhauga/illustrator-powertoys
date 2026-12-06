// The keys the panel keeps from Illustrator. The panel is a web page, and
// Chromium takes Ctrl+C, Ctrl+X, Ctrl+V and Ctrl+A (Cmd on macOS) for its
// own editing: pressed while the panel has the focus, they never reached
// Illustrator, so a row clicked and copied was not copied. The page sends
// them to the core, which runs Illustrator's Copy, Cut, Paste or Select All.
// Every other key goes on to Illustrator as before. No DOM here.

const COMMANDS = Object.freeze({ a: "selectall", c: "copy", v: "paste", x: "cut" });

// CEP's key codes: Windows virtual keys, and macOS's own.
const CODES = Object.freeze({
  win: { a: 65, c: 67, v: 86, x: 88 },
  mac: { a: 0, c: 8, v: 9, x: 7 },
});

// For CEP's registerKeyEventsInterest, so CEP never also hands them to
// Illustrator: each kept key with the primary modifier alone.
export function keptKeys(mac = false) {
  return Object.values(mac ? CODES.mac : CODES.win).map((keyCode) => (mac ? { keyCode, metaKey: true } : { keyCode, ctrlKey: true }));
}

// A text box, where the keys are the box's own.
function typing(target) {
  return Boolean(target && (target.isContentEditable || /^(INPUT|TEXTAREA|SELECT)$/i.test(target.tagName || "")));
}

// The letter of the key pressed: the character it types, or its place on
// the keyboard when that is not a Latin letter (another layout).
function letter(event) {
  const key = String(event.key || "").toLowerCase();
  if (/^[a-z]$/.test(key)) return key;
  const code = /^Key([A-Z])$/.exec(String(event.code || ""));
  return code ? code[1].toLowerCase() : "";
}

// The command a keydown stands for, or null: the primary modifier (Ctrl,
// or Cmd on macOS) with C, X, V or A and nothing else held, outside a text
// box.
export function keptCommand(event, mac = false) {
  if (!event) return null;
  const primary = mac ? event.metaKey : event.ctrlKey;
  const other = mac ? event.ctrlKey : event.metaKey;
  if (!primary || other || event.altKey || event.shiftKey || typing(event.target)) return null;
  return COMMANDS[letter(event)] || null;
}
