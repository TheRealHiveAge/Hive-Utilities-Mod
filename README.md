# Hive Utilities v3

A complete source rewrite for Geometry Dash targeting Geode SDK **6.2.0**.

## Clean build boundary

The v3 workflow compiles only files under `hive-v3/src/`. It does not compile the earlier `fresh/src`, `src/`, Hive API, or legacy utility implementation.

## Implemented locally

- A new Hive workspace with Dashboard, Gameplay, Creator, Social, Extensions and Settings pages.
- Fixed-size Hive controls, without the Geometry Dash ButtonSprite skin.
- Input Monitor HUD attached directly to PlayLayer, with an update-time attachment safeguard.
- Live jump press/release state, total press count and rolling one-second CPS.
- Session goal configuration and reset.
- Persistent build-note checkpoints.
- Local themes, profiles, module toggle and notifications.

## Not connected yet

- Trigger Organizer needs a verified editor object traversal API.
- Social account messages and friends need a game-account integration.
- Hive Cloud needs an actual backend.
- Geode remains responsible for installing and loading third-party mods.

## Build

Use the GitHub Actions workflow with Geode SDK 6.2.0. CMake only compiles `hive-v3/src/*.cpp`.
