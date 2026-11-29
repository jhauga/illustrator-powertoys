// The fallback transport: each request is an ExtendScript call to
// app.sendScriptMessage, which the core answers in its return value. It has
// no push channel, so the client polls core.poll for events.

import { evalScript } from "../cep.js";

// A string literal ExtendScript (ES3) can read: JSON's escapes, plus the two
// line separators ES3 does not allow inside a literal.
export function scriptString(text) {
  return JSON.stringify(text).replace(/\u2028/g, "\\u2028").replace(/\u2029/g, "\\u2029");
}

export function requestScript(text) {
  return `app.sendScriptMessage("IllustratorPowerToys", "ipt.request", ${scriptString(text)})`;
}

export function createScriptTransport(native) {
  let receiver = () => {};
  return {
    name: "script",
    pollEvents: true,
    send(text) {
      evalScript(native, requestScript(text), (result) => receiver(result));
    },
    onMessage(fn) {
      receiver = fn;
    },
    close() {},
  };
}
