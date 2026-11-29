# Template: Manual Checklist

Run with a build that includes the module, Illustrator 30.x, and a new
document, `Untitled-1`. Record each result as pass, fail, or not run,
with a note for every fail.

| # | Step | Expected | Windows | macOS |
| --- | --- | --- | --- | --- |
| 1 | Open PowerToys Settings and switch Template on | The status dot turns green | | |
| 2 | Choose Window > PowerToys > Template: Say Hello | The log gains `Hello, Untitled-1 (run n)`, n one more than the last run's (the count is kept between sessions) | | |
| 3 | Change Greeting to `Hi` and run the item again | The log gains `Hi, Untitled-1 (run n + 1)` | | |
| 4 | Switch Count each run off and run the item | The log line has no run number | | |
| 5 | Switch Template off | The menu item is greyed and does nothing | | |
| 6 | Restart Illustrator | Template is still off, and its settings are kept | | |
