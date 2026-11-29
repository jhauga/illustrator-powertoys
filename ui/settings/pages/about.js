// About: the version and the host, where settings and logs live, and links.

import { el } from "../../shared/kit/components.js";
import { openInBrowser } from "../../shared/cep.js";
import { REPOSITORY, SITE } from "../../shared/links.js";

// options: { info, openPath(kind) }
export function renderAbout({ info = {}, openPath }) {
  const paths = info.paths || {};
  const facts = el("dl", { class: "facts" });
  const add = (term, value) => facts.append(el("dt", {}, term), el("dd", {}, value));
  add("Version", el("span", { dataset: { fact: "version" } }, info.version || "unknown"));
  add("Illustrator", info.hostVersion || "unknown");
  add("System", info.platform === "macos" ? "macOS" : "Windows");
  add("Plug-in API", info.sdkApiVersion || "unknown");
  add("Safe mode", info.safeMode ? `On (${info.safeModeReason})` : "Off");
  add("Settings file", el("span", { class: "mono" }, paths.settingsFile || ""));
  add("Logs", el("span", { class: "mono" }, paths.logsDir || ""));

  const open = (kind, label) => el("button", { type: "button", class: "button", onclick: () => openPath(kind) }, label);
  const link = (url, label) => el("button", { type: "button", class: "button", onclick: () => openInBrowser(url) }, label);

  return [
    el("header", { class: "page-header" },
      el("div", { class: "titles" },
        el("h1", { tabindex: "-1" }, "About"),
        el("p", { class: "muted" }, "Illustrator PowerToys: small, independent modules that each fix one inconvenience."))),
    el("section", { class: "section card" }, facts),
    el("div", { class: "actions" },
      open("settings", "Open settings folder"),
      open("logs", "Open logs folder"),
      link(SITE, "Documentation"),
      link(REPOSITORY, "Source code")),
    el("p", { class: "muted" }, "Not affiliated with, endorsed by, or sponsored by Adobe or Microsoft."),
  ];
}
