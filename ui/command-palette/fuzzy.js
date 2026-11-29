// The Command Palette's search, without the DOM. A query matches a text
// when its letters appear in it in order; the score rewards word starts
// (so initials work: "nl" finds New Layer), letters in a row, a prefix and
// an exact title, and lets gaps cost a little. The menu path counts at a
// lower weight, and recently used commands come first among close scores.
// Linear in the text for each query letter: 2,000 commands take well under
// 5 ms.

const WORD_START = 8;
const FIRST_LETTER = 4;
const IN_A_ROW = 5;
const GAP = 0.2;
const PREFIX = 10;
const EXACT = 20;
const PATH_WEIGHT = 0.6;
const RECENT = 6;

const SEPARATORS = " >-_/.:(&";

function isWordStart(text, lower, j) {
  if (j === 0) return true;
  const before = text[j - 1];
  if (SEPARATORS.includes(before)) return true;
  // camelCase: a capital after a small letter
  return text[j] !== lower[j] && before === lower[j - 1] && before !== before.toUpperCase();
}

// Two rows of scores, kept between calls: a search scores thousands of
// texts.
let scratchA = new Float64Array(64);
let scratchB = new Float64Array(64);

function isSubsequence(q, lower) {
  let j = 0;
  for (let i = 0; i < q.length; i++) {
    j = lower.indexOf(q[i], j);
    if (j < 0) return false;
    j++;
  }
  return true;
}

// The best way to place the query's letters in the text, or 0 when they do
// not all appear in order. q is the query in lower case.
export function matchScore(q, text, lower = text.toLowerCase()) {
  if (!q) return 0;
  const n = lower.length;
  const m = q.length;
  if (m > n || !isSubsequence(q, lower)) return 0;
  if (scratchA.length < n) {
    scratchA = new Float64Array(n * 2);
    scratchB = new Float64Array(n * 2);
  }
  let prev = scratchA;
  let row = scratchB;
  prev.fill(-Infinity, 0, n);
  for (let i = 0; i < m; i++) {
    row.fill(-Infinity, 0, n);
    // best so far of prev[k] + GAP * k over k < j, for a gap from k to j
    let best = -Infinity;
    for (let j = 0; j < n; j++) {
      if (i > 0 && j > 0 && prev[j - 1] > -Infinity) best = Math.max(best, prev[j - 1] + GAP * (j - 1));
      if (lower[j] !== q[i]) continue;
      let letter = 1;
      if (isWordStart(text, lower, j)) letter += WORD_START + (j === 0 ? FIRST_LETTER : 0);
      if (i === 0) {
        row[j] = letter - GAP * j * 0.5;
        continue;
      }
      let value = best > -Infinity ? best - GAP * (j - 1) + letter : -Infinity;
      if (j > 0 && prev[j - 1] > -Infinity) value = Math.max(value, prev[j - 1] + letter + IN_A_ROW);
      row[j] = value;
    }
    [prev, row] = [row, prev];
  }
  let score = -Infinity;
  for (let j = 0; j < n; j++) score = Math.max(score, prev[j]);
  if (score === -Infinity) return 0;
  if (lower.startsWith(q)) score += PREFIX;
  if (lower === q) score += EXACT;
  return Math.max(score, 0.001);
}

// Where the query's letters land in the text, for showing them: the first
// in-order place, preferring word starts. Indexes into text.
export function matchPositions(query, text) {
  const q = query.toLowerCase().replace(/\s+/g, "");
  const lower = text.toLowerCase();
  const out = [];
  let j = 0;
  for (let i = 0; i < q.length; i++) {
    let found = -1;
    for (let k = j; k < lower.length; k++) {
      if (lower[k] !== q[i]) continue;
      if (found < 0) found = k;
      if (isWordStart(text, lower, k)) {
        found = k;
        break;
      }
      if (out.length && k === out[out.length - 1] + 1) break; // keep a run going
    }
    if (found < 0) return [];
    out.push(found);
    j = found + 1;
  }
  return out;
}

// Each command's texts in lower case, worked out once.
const lowered = new WeakMap();
function lowerOf(c) {
  let entry = lowered.get(c);
  if (!entry || entry.title !== c.title || entry.path !== c.path) {
    const full = c.path ? `${c.path} ${c.title}` : "";
    entry = { title: c.title, path: c.path, lowerTitle: c.title.toLowerCase(), full, lowerFull: full.toLowerCase() };
    lowered.set(c, entry);
  }
  return entry;
}

// The commands for a query, best first, at most max. An empty query lists
// the recent commands, newest first, and nothing else.
export function search(commands, query, { recents = [], max = 12 } = {}) {
  const q = query.trim().toLowerCase().replace(/\s+/g, " ");
  if (!q) {
    const byId = new Map(commands.map((c) => [c.id, c]));
    return recents.map((id) => byId.get(id)).filter(Boolean).slice(0, max).map((c) => ({ command: c, score: 0, recent: true }));
  }
  const compact = q.replace(/ /g, "");
  const rank = new Map(recents.map((id, i) => [id, recents.length - i]));
  const found = [];
  for (const c of commands) {
    const l = lowerOf(c);
    const title = matchScore(compact, c.title, l.lowerTitle);
    const full = l.full ? matchScore(compact, l.full, l.lowerFull) * PATH_WEIGHT : 0;
    let score = Math.max(title, full);
    if (score <= 0) continue;
    const recent = rank.get(c.id);
    if (recent) score += RECENT + recent;
    found.push({ command: c, score, recent: Boolean(recent) });
  }
  found.sort((a, b) => b.score - a.score || a.command.title.length - b.command.title.length ||
    a.command.title.localeCompare(b.command.title));
  return found.slice(0, max);
}
