// The few calls this UI makes into the CEP runtime, on its native object
// window.__adobe_cep__. Everything else talks to the core over the bridge.

export const THEME_CHANGED = "com.adobe.csxs.events.ThemeColorChanged";
// A panel's own menu (the flyout menu) had an item chosen.
export const PANEL_MENU_CLICKED = "com.adobe.csxs.events.flyoutMenuClicked";

// The runtime's native object, or null outside Illustrator (a browser preview).
export function nativeCep(win = globalThis.window) {
  return win && win.__adobe_cep__ ? win.__adobe_cep__ : null;
}

// Host details: appName, appVersion, appSkinInfo (UI colors) and more.
export function hostEnvironment(native) {
  if (!native) return null;
  try {
    return JSON.parse(native.getHostEnvironment());
  } catch {
    return null;
  }
}

export function extensionId(native) {
  try {
    return native ? native.getExtensionId() : "";
  } catch {
    return "";
  }
}

export function addEventListener(native, type, listener) {
  if (native) native.addEventListener(type, listener);
  return () => {
    if (native) native.removeEventListener(type, listener);
  };
}

export function dispatchEvent(native, type, data) {
  native.dispatchEvent({ type, scope: "APPLICATION", appId: "ILST", extensionId: extensionId(native), data });
}

export function evalScript(native, script, callback) {
  native.evalScript(script, callback || (() => {}));
}

export function openInBrowser(url, win = globalThis.window) {
  if (win && win.cep && win.cep.util && win.cep.util.openURLInDefaultBrowser) {
    win.cep.util.openURLInDefaultBrowser(url);
  } else if (win) {
    win.open(url, "_blank", "noopener");
  }
}

// CEP hands Tab to Illustrator rather than the page, which then moves the
// focus between text boxes only. Keys asked for here reach the page
// instead. A key is { keyCode, shiftKey?, ctrlKey?, altKey?, metaKey? },
// with the system's own key code.
export function keepKeys(native, keys) {
  if (!native || typeof native.registerKeyEventsInterest !== "function") return false;
  try {
    return native.registerKeyEventsInterest(JSON.stringify(keys)) !== false;
  } catch {
    return false;
  }
}

// Tab and Shift+Tab, for moving through every control of a page.
export function tabKeys(platform = globalThis.navigator ? globalThis.navigator.platform : "") {
  const keyCode = /^Mac/.test(platform || "") ? 48 : 9;
  return [{ keyCode }, { keyCode, shiftKey: true }];
}

// A panel's own menu, behind the button at its top right, from XML:
// <Menu><MenuItem Id="" Label="" Enabled="true" Checked="false"/></Menu>,
// a Label of "---" being a line between items. False when CEP refused it.
export function setPanelMenu(native, xml) {
  if (!native || typeof native.invokeSync !== "function") return false;
  try {
    native.invokeSync("setPanelFlyoutMenu", xml);
    return true;
  } catch {
    return false;
  }
}

export function closeWindow(native) {
  if (native) native.closeExtension();
}

// The system's folder chooser, from CEP's own window.cep.fs: the chosen
// path, or null when cancelled or not available.
export function chooseFolder(title, initialPath = "", win = globalThis.window) {
  const fs = win && win.cep && win.cep.fs;
  if (!fs || typeof fs.showOpenDialogEx !== "function") return null;
  const result = fs.showOpenDialogEx(false, true, title, initialPath || "");
  if (!result || result.err || !Array.isArray(result.data) || !result.data.length) return null;
  return result.data[0] || null;
}
