// Which rows a virtual list draws: only those in view, plus some above and
// below, inside a spacer as tall as every row and the room after the last.
// No DOM here.

export const OVERSCAN = 10;

// The rows to draw for a scroll position: [first, last), and where the
// first one sits.
export function windowFor({ scrollTop, viewport, rowHeight, count, overscan = OVERSCAN }) {
  if (count <= 0 || rowHeight <= 0) return { first: 0, last: 0, top: 0 };
  const first = Math.max(0, Math.floor(Math.max(scrollTop, 0) / rowHeight) - overscan);
  const last = Math.min(count, Math.ceil((Math.max(scrollTop, 0) + Math.max(viewport, 0)) / rowHeight) + overscan);
  return { first, last: Math.max(first, last), top: first * rowHeight };
}

export function contentHeight(count, rowHeight, bottomPadding) {
  return Math.max(0, count) * rowHeight + Math.max(0, bottomPadding);
}

// A wheel event's distance in pixels, times the panel's own multiplier:
// line steps (deltaMode 1) are a row each, page steps (2) a viewport.
export function wheelPixels(event, { multiplier = 1, rowHeight, viewport }) {
  const unit = event.deltaMode === 1 ? rowHeight : event.deltaMode === 2 ? viewport : 1;
  return event.deltaY * unit * multiplier;
}

// The scroll position that brings a row fully into view, or the same one.
export function scrollToShow(index, { scrollTop, viewport, rowHeight }) {
  const top = index * rowHeight;
  if (top < scrollTop) return top;
  if (top + rowHeight > scrollTop + viewport) return top + rowHeight - viewport;
  return scrollTop;
}
