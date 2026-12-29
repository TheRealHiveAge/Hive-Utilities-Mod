# Hive Utilities v3.1.0

A Geometry Dash utility workspace targeting Geode SDK **6.2.0**.

## Workspace

- Responsive popup with Dashboard, Gameplay, Creator, Social, Modules, Settings, Statistics and Feature Suite pages.
- Native Geometry Dash button styling and a persistent navigation sidebar.
- Local-first storage through Geode saved values.

## Gameplay and creator tools

- **Input Monitor Pro:** Classic and Platformer input state, P1/P2, press/release totals, rolling CPS, input history, personal records and an editable HUD.
- **FPS & Performance Monitor:** current FPS, rolling average, minimum FPS, frame time and instability warnings.
- **Attempt Analyzer:** attempts, deaths, completions, best progress, average progress and recent outcome history.
- **Session Goals:** jump-input goals with progress tracking.
- **Creator Notes:** per-level notes, tasks, checkpoints and change history.
- **Session HUD:** session uptime, attempt duration, best/recent progress, FPS, CPS and goal progress.
- **Feature Suite:** 100 live insights across session, performance, input, attempts, creator, goals, HUD, workspace, history and diagnostics. The dashboard values are computed from live or locally saved data; unavailable metrics are labelled accordingly.
- **Local Notifications, Themes, Profiles and session statistics.**

## Audio safety

Hive Utilities v3.1.0 does not install audio hooks or call the game's audio playback, pause, stop or volume APIs. The session overlay only reads gameplay statistics and draws UI labels.

## Build

GitHub Actions builds the mod for Windows using Geode SDK **6.2.0**. CMake compiles `hive-v3/src/*.cpp`; legacy source folders are outside the v3 build boundary.
