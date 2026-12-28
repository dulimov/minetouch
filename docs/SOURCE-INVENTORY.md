# Source inventory

This initial private snapshot contains the reviewed MineTouch touchscreen core, not a complete launcher distribution.

- `src/touch_tracker.h` — multi-pointer state tracking.
- `src/touch_event.h` — GameActivity event translation.
- `tests/test_multitouch.cpp`, `tests/test_touch_event.cpp`, `tests/test_touch_gestures.cpp` — unit tests for the touch components.

The standalone multi-touch test was compiled and executed successfully with a C++17 compiler. The GameActivity-dependent tests require the upstream Android support headers and have not yet been rerun in this export. Tests do not establish online multiplayer compatibility.

Other launcher integration files will be admitted after review of private configuration, upstream provenance, and applicable licenses. No game binaries, accounts, world data, logs, internal infrastructure instructions, or historic private Git branches are included.
