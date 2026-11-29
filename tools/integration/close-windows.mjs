// Closes any PowerToys window a scenario left open, through the window's
// debug port, so the next scenario starts with none of ours open. run.ps1
// calls it after every scenario. Illustrator has hung inside
// documents.add() while a CEP window was open, with none of the plug-in's
// code running.

import { PORTS, closeWindow } from './lib/ui.mjs';

async function listening(port) {
  try {
    const answer = await fetch(`http://127.0.0.1:${port}/json/list`, { signal: AbortSignal.timeout(1000) });
    return answer.ok;
  } catch {
    return false;
  }
}

const closed = [];
for (const [name, port] of Object.entries(PORTS)) {
  if (await listening(port)) {
    await closeWindow(port);
    closed.push(name);
  }
}
console.log(JSON.stringify({ closed }));
