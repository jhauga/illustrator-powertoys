# S3: CEP to C++ Bridge

Status, 11-29-26: answered for Windows and Illustrator 30.8.2. Pass. CSXS
stays the transport; bulk methods go over the script transport.

## Question

Do CSXS events carry requests and responses reliably? On which thread do
callbacks arrive? What are the latency and the payload ceiling? What happens
with several of our extensions open, a panel reloaded, a panel closed
mid-request?

## Method

`drivers/S3-bench.ps1` started an Illustrator of its own with the spike
build; `S3-bench.mjs` drove `ui/spikes/bench.js` in the settings window
through its debugging port. The page called `core.bench.echo` (spike builds
only) in sequence at 1 KB, 64 KB, 1 MB and 3.5 MB, then 100 at once, with
the probe's palette window open as a second extension, during a reload and
a close, and once more after reopening; then the same over the `script`
transport (`evalScript`, then `app.sendScriptMessage`). The core counted
callbacks that arrived off the main thread.

## Data

| Phase | Size | Round trips | Intact | Median | p95 | Max |
| --- | --- | --- | --- | --- | --- | --- |
| CSXS | 1 KB | 1000 | 1000 | 15.6 ms | 16.7 ms | 543 ms (the first) |
| CSXS | 64 KB | 1000 | 1000 | 15.6 ms | 18.3 ms | 28 ms |
| CSXS | 1 MB | 200 | 200 | 620 ms | 668 ms | 752 ms |
| CSXS | 3.5 MB | 30 | 30 | 6.38 s | 6.51 s | 6.60 s |
| CSXS | 4 MB | 1 | 0 | no answer; the client timed out at 30 s | | |
| Script | 1 KB | 200 | 200 | 15.6 ms | 16.3 ms | 74 ms |
| Script | 64 KB | 200 | 200 | 15.6 ms | 16.9 ms | 18 ms |
| Script | 1 MB | 20 | 20 | 116 ms | 129 ms | 129 ms |
| CSXS after reopening | 64 KB | 100 | 100 | 16.1 ms | 29.2 ms | 30 ms |

- 100 CSXS requests at once: all answered, in 96 ms; 50 over the script
  transport: 29 ms.
- With a second extension open, after a reload mid-burst and a close
  mid-burst: every request was answered or failed cleanly, and the page
  worked again after reopening.
- 5195 requests in all, none handled off the main thread (`offThread: 0`).
- 15.6 ms is one tick of a 64 Hz timer: small round trips wait for the next
  tick on either transport.
- A request over the 4 MB limit (`kMaxRequestBytes`) is dropped without an
  answer.

## Answer

CSXS events carry requests and responses reliably, on the main thread, with
a 64 KB p95 of 18.3 ms (bar: 20 ms) and 1 MB intact. Large payloads are slow
over CSXS (620 ms for 1 MB) and five times faster over the script transport.

## Design Changed

- The bridge (`ui/shared/bridge/`): CSXS for requests, responses and pushed
  events, as designed. The client sends a request over the script transport when
  its method is marked bulk in the method table (the Custom Layers Panel's tree
  and page reads), with no change to the client API.
- The core answers a request over the limit with an `invalid` error instead
  of dropping it (P6).

## Fallback

None needed.
