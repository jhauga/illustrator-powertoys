// The default transport: CSXS events through the CEP runtime. Requests go out
// as bridge.request; the core answers with bridge.response and pushes
// bridge.event. Both are application-wide, so the client drops what is not
// addressed to it.

import { CSXS_EVENTS } from "./envelope.js";
import { addEventListener, dispatchEvent } from "../cep.js";

export function createCsxsTransport(native) {
  let receiver = () => {};
  // The runtime hands event data over as a string, or already parsed.
  const onEvent = (event) => receiver(event && event.data);
  const stop = [
    addEventListener(native, CSXS_EVENTS.response, onEvent),
    addEventListener(native, CSXS_EVENTS.event, onEvent),
  ];
  return {
    name: "csxs",
    send(text) {
      dispatchEvent(native, CSXS_EVENTS.request, text);
    },
    onMessage(fn) {
      receiver = fn;
    },
    close() {
      for (const s of stop) s();
    },
  };
}
