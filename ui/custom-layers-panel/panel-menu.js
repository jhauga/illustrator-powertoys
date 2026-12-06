// The panel's own menu, behind the button at its top right (the flyout
// menu): Power Rename, three switches that are the module's settings, and
// the way to the rest of its settings. CEP takes the menu as XML and says
// which item was chosen with an event (cep.js has both calls); the XML and
// reading the event are here, without the DOM.

export const POWER_RENAME = "powerRename";
export const SETTINGS = "settings";

// The switches: each item's id is its setting's key.
export const SWITCHES = Object.freeze([
  { key: "dragCopyMovesDown", label: "Drag-n-Copy Layer Moves Down" },
  { key: "pathfinderKeepsTopName", label: "Pathfinder Keeps Top Layer Name" },
  { key: "groupKeepsTopName", label: "Group Keeps Top Layer Name" },
]);

function attr(text) {
  return String(text).replace(/&/g, "&amp;").replace(/"/g, "&quot;").replace(/</g, "&lt;").replace(/>/g, "&gt;");
}

function item(id, label, { enabled = true, checked = false } = {}) {
  return `<MenuItem Id="${attr(id)}" Label="${attr(label)}" Enabled="${enabled}" Checked="${checked}"/>`;
}

// The menu's XML for setPanelFlyoutMenu, each switch checked as settings
// say; Power Rename only with a document's rows shown.
export function menuXml(settings = {}, { canRename = true } = {}) {
  return [
    "<Menu>",
    item(POWER_RENAME, "Power Rename…", { enabled: canRename }),
    '<MenuItem Label="---"/>',
    ...SWITCHES.map((s) => item(s.key, s.label, { checked: Boolean(settings[s.key]) })),
    '<MenuItem Label="---"/>',
    item(SETTINGS, "Panel Settings…"),
    "</Menu>",
  ].join("");
}

// The chosen item's id from the click event, whose data has come as an
// object, as JSON and as XML (<menuId>...</menuId>) in CEP's versions; ""
// when there is none.
export function clickedId(event) {
  let data = event && event.data !== undefined ? event.data : event;
  if (typeof data === "string") {
    const text = data.trim();
    if (text.startsWith("{")) {
      try {
        data = JSON.parse(text);
      } catch {
        return "";
      }
    } else {
      const m = /<menuId>([^<]*)<\/menuId>/.exec(text);
      return m ? m[1].trim() : "";
    }
  }
  return data && typeof data.menuId === "string" ? data.menuId : "";
}

// The setting a switch's click changes, as a core.setSettings patch, or
// null when the item is not a switch.
export function switchPatch(id, settings = {}) {
  const s = SWITCHES.find((x) => x.key === id);
  return s ? { [s.key]: !settings[s.key] } : null;
}
