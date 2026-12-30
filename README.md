# Hive Utilities v3.11.0

A redesigned, local-first Geometry Dash utility workspace targeting **Geode SDK 6.2.0**.

## Visual system

- Custom desktop-style workspace with a permanent sidebar and a responsive content area. Screen-space anchoring and panel child coordinates are normalized to prevent off-screen offsets and background drift.
- Dark graphite surfaces, violet accent (Obsidian) and cyan accent (Arctic).
- System-font labels, custom panels and buttons drawn at runtime.
- Animated window entrance, page transitions, card reveals and interactive button feedback.
- The redesigned workspace, gameplay HUDs and Creator Notes use custom-drawn controls and the Geode Loader's bundled `mdFont` resource. The Creator Notes fields no longer reference Geometry Dash's `chatFont.fnt`.
- The main launcher is a custom Geode button attached to \`MenuLayer\`.

## Gameplay and creator tools

- **Input Monitor Pro:** Classic and Platformer input states, P1/P2, press/release totals, rolling CPS, input history, personal records and an editable HUD.
- **Input Rhythm Analyzer:** average/median input gap, fastest/slowest intervals, standard deviation, a consistency score and a live chart of the latest 32 intervals.
- **Input Hold Analyzer:** press-to-release durations with average, median, shortest/longest, standard deviation and a chart of recent hold lengths.
- **Input Breakdown:** per-player Jump/Left/Right press and release counts, action distribution bars and P1/P2 share.
- **Geode-native typography:** Creator Notes use the Geode Loader's own bitmap font, with no Geometry Dash font asset.
- **FPS & Performance Monitor:** current FPS, rolling average, minimum FPS, frame time and instability warnings.
- **Frame Time Analyzer:** mean/median frame time, P95/P99 percentiles, worst frame, counts above 33.3/50 ms and a chart of the latest 60 frames.
- **Attempt Analyzer:** attempts, deaths, completions, best progress, average progress and recent outcome history.
- **Session Goal Center:** editable jump-input targets, progress bar, quick presets and milestone-alert control.
- **Progress Bookmarks:** save up to 30 progress points per level and inspect the latest 12 in a visual history window.
- **Unified Session Reports:** export per-level outcomes and bookmarks plus frame-time percentiles/samples, input rhythm, hold durations and P1/P2 action breakdowns into one CSV.
- **Progress Milestones:** animated in-game banners at 25%, 50%, 75%, 90% and 100% progress.
- **Attempt Analyzer:** recent-outcome bar chart, median, recent-five average, range and per-level statistics.
- **Creator Notes:** per-level notes, tasks, checkpoints and change history.
- **Session HUD:** session uptime, attempt duration, best/recent progress, FPS, CPS and goal progress.
- **Feature Suite:** 100 live insights across session, performance, input, attempts, creator, goals, HUD, workspace, history and diagnostics.
- **Local Notifications, Themes, Profiles and session statistics.**

## Dependencies

- **Geode SDK / Loader 6.2.0** — build SDK and runtime platform.
- **Node IDs (\`geode.node-ids >= v1.25.1\`)** — required by the pause-layer hook, which uses stable node IDs to attach the custom HUD editor entry without relying on child indices.

All visual controls use the Geode SDK's built-in \`geode::ui::Button\` API and Cocos2d nodes. Hotkeys use Geode's built-in keybind settings and event API, so no separate keybind dependency is required. Input timing and action distribution are measured locally from existing press/release events. Frame-time samples are kept in memory (latest 240) while the Performance HUD is active. No gameplay samples are uploaded. Unified CSV reports use Geode's cross-platform file API and stay inside the mod-specific save folder. They combine attempt progress, bookmarks, frame-time samples, input cadence/hold samples and action counts.

## Audio safety

Hive Utilities does not install audio hooks or call the game's audio playback, pause, stop or volume APIs. Gameplay overlays read statistics and draw custom UI only.

## Build

GitHub Actions builds the mod for Windows using Geode SDK **6.2.0**. CMake compiles \`hive-v3/src/*.cpp\`; legacy source folders are outside the v3 build boundary.
