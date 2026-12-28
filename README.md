# Hive Utilities v3

A Geometry Dash utility workspace targeting Geode SDK **6.2.0**.

## Workspace

- Responsive popup layout that adapts to the available screen size.
- Native Geometry Dash button styling, clearer type hierarchy, and a persistent seven-page navigation sidebar.
- Dashboard, Gameplay, Creator, Social, Modules, Settings, and Statistics pages.

## Implemented features

- **Input Monitor:** Classic and Platformer input state, P1/P2 state display, press/release totals, and rolling one-second CPS.
- **HUD placement:** choose one of the four screen corners; the new position is applied when the next level starts.
- **Session Goals:** cycle through 100, 250, and 500 jump-input targets. Changing the target resets its progress.
- **Session Statistics:** lifetime input total and personal best CPS are saved locally. Current-attempt presses and releases are shown separately.
- **Build Notes:** save local checkpoints with a running count and the latest checkpoint label. This is not yet a free-form note editor or full history.
- **Local Notifications:** count and show the latest local event, with a clear-history action.
- **Themes and Profiles:** local Obsidian/Arctic theme and Default/Creator/Practice profile selections.
- **Module switch:** disables the current input-tracking module and its counters.

## Not connected or not ready

- Trigger Organizer remains disabled until safe Geometry Dash editor-object traversal is validated.
- Build Notes still needs editable notes and a browsable checkpoint history.
- Social friends/messages need an account integration.
- Hive Cloud needs a real backend and account system.
- Geode remains responsible for installing and loading third-party mods.

## Build

The GitHub Actions workflow builds the mod for Windows with Geode SDK **6.2.0**. CMake compiles only `hive-v3/src/*.cpp`; legacy source folders are outside the v3 build boundary.