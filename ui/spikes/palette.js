// Spike S2: how fast a palette window opens. The page tells the core it is
// ready as soon as its script runs; the core times open-to-ready and asks the
// page to close when it is timing a series. Opened outside a series, the
// window stays open (S3 uses it as a second extension).

import { createClient } from "../shared/bridge/client.js";
import { createCsxsTransport } from "../shared/bridge/transport-csxs.js";
import { closeWindow, extensionId, nativeCep } from "../shared/cep.js";
import { followHostTheme } from "../shared/kit/theme.js";

const pageMs = performance.now();
const native = nativeCep();
const status = document.getElementById("status");
followHostTheme(native, document, () => "followIllustrator");

const client = createClient({ transport: createCsxsTransport(native), client: "spike-palette" });
const extension = extensionId(native);

// A window that cannot reach the core closes itself, so a series never
// waits on it.
const giveUp = globalThis.setTimeout(() => closeWindow(native), 4000);

client
  .request("spike-probes.s2.windowReady", { extension, pageMs })
  .then((result) => {
    globalThis.clearTimeout(giveUp);
    if (result && result.close) closeWindow(native);
    else status.textContent = `Spike window open (${extension}). Ready after ${Math.round(pageMs)} ms.`;
  })
  .catch((error) => {
    status.textContent = `Could not reach the core: ${error.message}`;
  });
