// A module's own page below its settings form: ui.settingsPage in its
// module.json names an ES module in the HTML side's folder (the parent of
// this one) that exports render(container, api). The page is loaded once
// and drawn again with every render of the window, into a new container.

const PAGE_FORM = /^[a-z0-9]+(-[a-z0-9]+)*(\/[a-z0-9]+(-[a-z0-9]+)*)*\.js$/;

// The page's path, or null when the module has none or names one that is
// not a plain relative path (the core refuses those too).
export function pagePath(module) {
  const path = module && module.ui ? module.ui.settingsPage : null;
  return typeof path === "string" && PAGE_FORM.test(path) ? path : null;
}

export function createPageLoader(importer = (path) => import(`../${path}`)) {
  const loaded = new Map();
  return {
    load(path) {
      if (!loaded.has(path)) {
        loaded.set(path, Promise.resolve().then(() => importer(path)).then((page) => {
          if (!page || typeof page.render !== "function") throw new Error(`${path} exports no render(container, api)`);
          return page;
        }));
      }
      return loaded.get(path);
    },
  };
}

// What a page may use: requests and events through the window's bridge
// client, and its module's settings as they are now. The events it
// subscribes to end when dispose() runs, before the page is drawn again.
export function createPageApi({ module, request, on, values }) {
  const subscriptions = [];
  const api = Object.freeze({
    module,
    settings: values || {},
    request: (method, params = {}) => request(method, params),
    on(topic, fn) {
      const off = on(topic, fn);
      subscriptions.push(off);
      return off;
    },
  });
  return {
    api,
    dispose() {
      while (subscriptions.length) subscriptions.pop()();
    },
  };
}
