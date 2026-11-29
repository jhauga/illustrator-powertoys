// Bridge protocol v1 envelopes, the same on every transport (see the core's
// lib/Envelope.h):
//   {"v":1,"kind":"request","id":"settings-1","client":"settings","method":"core.hello","params":{}}
//   {"v":1,"kind":"response","id":"settings-1","client":"settings","ok":true,"result":{}}
//   {"v":1,"kind":"event","topic":"core.settingsChanged","payload":{},"seq":12}

export const PROTOCOL = 1;

export const CSXS_EVENTS = Object.freeze({
  request: "com.illustratorpowertoys.bridge.request",
  response: "com.illustratorpowertoys.bridge.response",
  event: "com.illustratorpowertoys.bridge.event",
});

export function makeRequest(id, client, method, params = {}) {
  return { v: PROTOCOL, kind: "request", id, client, method, params };
}

// A response or event from the core, as an object, or null when the data is
// not one (other extensions can send on the same event names).
export function parseMessage(data) {
  let message = data;
  if (typeof data === "string") {
    try {
      message = JSON.parse(data);
    } catch {
      return null;
    }
  }
  if (!message || typeof message !== "object" || message.v !== PROTOCOL) return null;
  if (message.kind === "response") {
    if (typeof message.ok !== "boolean") return null;
    return message;
  }
  if (message.kind === "event") {
    if (typeof message.topic !== "string") return null;
    return message;
  }
  return null;
}
