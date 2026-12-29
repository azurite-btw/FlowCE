# Left to do on the TI-84 Evo

The open work of the Evo port only, after build 2 (2026-12-29). What concerns both calculators is in the CE's list, [remaining.md](remaining.md) on the `speed` branch, and comes here with a merge. When an item is done, delete it here and note it under Builds in the [README](../README.md).

## Open

- **Two problems run out of memory:** `integrate(x^2/(x^8+1),x,0,inf)` needs 137 KB (no exact answer on the PC either), the steps of `integrate(sqrt(x)/sqrt(1+x^3),x)` 288 KB. About 80 KB is free for a calculation, besides a 40 KB reserve.
- **Not tested:** the File menu's "Run session", and more than 31 saved files (the list stops at 31: `os_file_browser`, `src/k_csdk.c`).

## Low priority

- **Saving while idle, at the main screen only** (`getkey`, `src/k_csdk.c`): with a graph, a menu or steps open nothing is saved until FlowCE quits.

## Waits for rEVOluTIon

Its SDK has no call for these.

- The battery's level (`src/focus.cc`: none is drawn).
- Turning off after a while (`getkey`, `src/k_csdk.c`).
- The calculator's own Y= and matrices (`src/file.cc`, `src/console.cc`): out of the File menu; `x^2=>Y1` is stored in FlowCE only, and says so.
- ON alone to stop a calculation (`evo/app/sys.c`): `clear` does it.

## Room

The app is 2,384,356 bytes. 2,398,804 is the largest file tried on a real Evo, and it ran ([evo/sizetest](../evo/sizetest/README.md)), so 15 KB are left before a larger size has to be tried.

## Looked at

- **A higher resolution:** the screen is 320 x 240 pixels, as the CE's, and FlowCE uses all of them.
- **Smoother letters** instead of build 2's sharper ones (8 or 16 shades for 4): hardly to be seen in a comparison, a little softer, and 16 shades take 30 KB more for the fonts. The palette has no room for 8 shades of all color pairs; a 16-bit screen would take 77 KB from the calculations.
- **Code paced by the frame rate:** only `hold` (`src/focus_graph.cc`), capped since build 1. The other animations, the busy dots and the repeated keys go by the clock.
