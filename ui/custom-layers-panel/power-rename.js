// Power Rename: many rows' names at once. Find text, or a regular
// expression, in each name and put Replace in its place; change the case of
// the letters; number the rows with ${}. The rows are those the panel shows,
// top first. DOM-free, so the rules are tested in Node; rename-sheet.js
// draws the sheet and the core makes every name one undo step.

export const FORMATS = Object.freeze([
  { value: "none", label: "As typed" },
  { value: "lower", label: "lowercase" },
  { value: "upper", label: "UPPERCASE" },
  { value: "title", label: "Title Case" },
  { value: "words", label: "Capitalize Each Word" },
]);

// The longest name the core takes, in UTF-8 bytes.
export const MAX_NAME = 1000;
// How many digits ${padding=} may ask for.
export const MAX_PADDING = 10;

const COUNTER_HELP = "${} numbers the rows; ${start=1,increment=1,padding=2} sets how.";

// --- Choosing the rows ----------------------------------------------------------

const isLayerKind = (kind) => kind === "layer" || kind === "sublayer";

// The rows to rename, top first, from the rows the panel shows: none of its
// Show more rows nor a layer a module keeps for itself; only the selected
// ones (a Set of ids) when scope is "selected"; layers, objects or both.
export function scopeRows(rows, { scope = "selected", layers = true, objects = true, selected = new Set() } = {}) {
  const out = [];
  for (const row of rows) {
    const n = row.node;
    if (row.more || !n || n.decorative) continue;
    if (isLayerKind(n.kind) ? !layers : !objects) continue;
    if (scope === "selected" && !selected.has(n.id)) continue;
    out.push({ id: n.id, kind: n.kind, name: n.name, unnamed: Boolean(n.unnamed) });
  }
  return out;
}

// --- Find and Replace ------------------------------------------------------------------

function escapeRegExp(text) {
  return text.replace(/[.*+?^${}()|[\]\\]/g, "\\$&");
}

// Find as a RegExp, { re: null } for an empty Find (the whole name), or
// { error } when it is not a regular expression.
export function compileFind({ find = "", regex = false, matchAll = false, caseSensitive = false } = {}) {
  if (find === "") return { re: null };
  const flags = `${matchAll ? "g" : ""}${caseSensitive ? "" : "i"}`;
  try {
    return { re: new RegExp(regex ? find : escapeRegExp(find), flags) };
  } catch (error) {
    return { error: `Find is not a regular expression: ${error.message}` };
  }
}

// The inside of ${...}: start, increment and padding, each at most once, in
// any order; null when it is something else.
export function parseCounter(inner) {
  const counter = { start: 1, increment: 1, padding: 0 };
  if (inner.trim() === "") return counter;
  const seen = new Set();
  for (const part of inner.split(",")) {
    const m = /^\s*(start|increment|padding)\s*=\s*(-?\d{1,9})\s*$/i.exec(part);
    if (!m) return null;
    const key = m[1].toLowerCase();
    if (seen.has(key)) return null;
    seen.add(key);
    counter[key] = Number(m[2]);
  }
  if (counter.padding < 0 || counter.padding > MAX_PADDING) return null;
  return counter;
}

// The counter's text for the index-th row it numbers (0 for the first).
export function counterText(counter, index) {
  const value = counter.start + index * counter.increment;
  const digits = String(Math.abs(value)).padStart(counter.padding, "0");
  return value < 0 ? `-${digits}` : digits;
}

// Replace as parts: { text }, { counter } for ${...}, and, with a regular
// expression, { group, digits } for $0 to $99 and $& ($$ is a $). Or { error }.
export function parseReplace(text = "", regex = false) {
  const parts = [];
  let literal = "";
  const flush = () => {
    if (literal) parts.push({ text: literal });
    literal = "";
  };
  for (let i = 0; i < text.length;) {
    const next = text[i + 1];
    if (text[i] === "$" && next === "{") {
      const end = text.indexOf("}", i + 2);
      const counter = end < 0 ? null : parseCounter(text.slice(i + 2, end));
      if (!counter) return { error: `Replace has a \${ it cannot read. ${COUNTER_HELP}` };
      flush();
      parts.push({ counter });
      i = end + 1;
    } else if (regex && text[i] === "$" && next === "$") {
      literal += "$";
      i += 2;
    } else if (regex && text[i] === "$" && next === "&") {
      flush();
      parts.push({ group: 0, digits: "&" });
      i += 2;
    } else if (regex && text[i] === "$" && next >= "0" && next <= "9") {
      const two = text[i + 2] >= "0" && text[i + 2] <= "9";
      const digits = two ? next + text[i + 2] : next;
      flush();
      parts.push({ group: Number(digits), digits });
      i += 1 + digits.length;
    } else {
      literal += text[i];
      i += 1;
    }
  }
  flush();
  return { parts };
}

// A $n for a match: as String.prototype.replace reads one, $12 is group 1
// and a 2 when there is no group 12; one that is no group stays as typed.
function groupText(part, match) {
  if (part.digits === "&") return match[0];
  if (part.group < match.length) return match[part.group] ?? "";
  if (part.digits.length === 2) {
    const one = Number(part.digits[0]);
    if (one < match.length) return (match[one] ?? "") + part.digits[1];
  }
  return `$${part.digits}`;
}

function fill(parts, match, index) {
  let out = "";
  for (const p of parts) {
    if (p.text !== undefined) out += p.text;
    else if (p.counter) out += counterText(p.counter, index);
    else out += groupText(p, match);
  }
  return out;
}

// The name with Find replaced, or null when Find is not in it. An empty
// Find is the whole name, replaced only when Replace has something in it.
export function replaceName(name, re, parts, index) {
  if (!re) return parts.length ? fill(parts, [name], index) : name;
  re.lastIndex = 0;
  let out = "";
  let last = 0;
  let found = false;
  for (let m = re.exec(name); m; m = re.global ? re.exec(name) : null) {
    found = true;
    out += name.slice(last, m.index) + fill(parts, m, index);
    last = m.index + m[0].length;
    if (m[0] === "") re.lastIndex += 1; // an empty match moves on
  }
  re.lastIndex = 0;
  return found ? out + name.slice(last) : null;
}

// --- Case ---------------------------------------------------------------------------------

const WORD = /[\p{L}\p{N}]+(?:['’][\p{L}\p{N}]+)*/gu;
const SMALL_WORDS = new Set(["a", "an", "and", "as", "at", "but", "by", "for", "in", "nor", "of", "on", "or", "the", "to", "up", "yet"]);

function capitalize(word) {
  const lower = word.toLowerCase();
  const first = String.fromCodePoint(lower.codePointAt(0));
  return first.toUpperCase() + lower.slice(first.length);
}

// Title Case leaves the small words (a, of, the and the like) in lowercase,
// except first and last; Capitalize Each Word capitalizes every one.
export function formatCase(text, format) {
  switch (format) {
    case "lower": return text.toLowerCase();
    case "upper": return text.toUpperCase();
    case "words": return text.replace(WORD, capitalize);
    case "title": {
      const count = (text.match(WORD) || []).length;
      let i = 0;
      return text.replace(WORD, (word) => {
        const k = i++;
        const small = k > 0 && k < count - 1 && SMALL_WORDS.has(word.toLowerCase());
        return small ? word.toLowerCase() : capitalize(word);
      });
    }
    default: return text;
  }
}

// --- The plan ------------------------------------------------------------------------------

function utf8Length(text) {
  return new TextEncoder().encode(text).length;
}

// Why a row cannot take a name, or null: as the core's NameProblem says.
export function nameProblem(kind, name) {
  if (utf8Length(name) > MAX_NAME) return "That name is too long.";
  if (/[\r\n]/.test(name)) return "A name is one line.";
  if (name === "" && isLayerKind(kind)) return "A layer needs a name.";
  return null;
}

// What renaming the rows (from scopeRows) would do: { error } when Find or
// Replace cannot be read; else { items, changes, problems, matched }, items
// being the rows whose name changes, top first, as { id, kind, from, to,
// problem }. ${} counts the rows Find is in, top first. An object showing
// its default name (unnamed) is named only by Find and Replace, not by the
// case alone; an object's empty name gives it its default name again.
export function planRename(rows, options = {}) {
  const find = compileFind(options);
  if (find.error) return { error: find.error };
  const replace = parseReplace(options.replace || "", Boolean(options.regex));
  if (replace.error) return { error: replace.error };
  const items = [];
  let matched = 0;
  let problems = 0;
  for (const row of rows) {
    const replaced = replaceName(row.name, find.re, replace.parts, matched);
    if (replaced === null) continue;
    matched += 1;
    if (row.unnamed && (replaced === row.name || replaced === "")) continue;
    const to = formatCase(replaced, options.format);
    if (to === row.name) continue;
    const problem = nameProblem(row.kind, to);
    if (problem) problems += 1;
    items.push({ id: row.id, kind: row.kind, from: row.name, to, problem });
  }
  return { items, changes: items.length - problems, problems, matched };
}

// What the core is sent: the names that can be given, as { id, name }.
export function renames(plan) {
  return (plan.items || []).filter((i) => !i.problem).map((i) => ({ id: i.id, name: i.to }));
}
