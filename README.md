# Hive Utilities

A clean rewrite of Hive Utilities for Geometry Dash, targeting **Geode 6.2.0**.

## Rewrite principles

- No legacy Hive Utilities or Hive API source is compiled or linked.
- The build compiles only files under `fresh/src/`.
- The initial interface uses native Geode UI and does not create a custom fullscreen color layer.
- Screens will be viewport-bounded and will own only the nodes they create.
- Feature modules are introduced only after the base UI is verified in-game.
- Hive Cloud is not advertised as functional until a real backend exists.

## Build

Requirements:
- Geode SDK 6.2.0
- Compatible Geode CLI
- CMake 3.21+
- C++23 toolchain

Set `GEODE_SDK` to the Geode 6.2.0 SDK directory, then configure and build with CMake.

## First milestone

The first milestone intentionally contains only a small HIVE button on the Geometry Dash main menu and a native Geode alert. This provides a clean, testable baseline before adding the Dashboard, Gameplay, Creator, Social, Extensions and Settings workspace.
