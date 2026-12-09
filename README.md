# Frame Margin

Clean Geode 6.1.0 project foundation targeting Geometry Dash 2.2091 (Windows).

## Current state

This is the clean project foundation:
- Geode metadata targets 2.2091 / 6.1.0.
- Global margin setting: Off, 2, 4, 8, 12, 16.
- Per-mode overrides for Cube, Ship, Ball, UFO, Wave, Robot, Spider and Swing.
- Each mode can inherit the global value with `Global`.
- Geode persists settings automatically.

**Important:** this build does not yet alter gameplay input. The predictive/input-window
implementation is a separate engineering step and must be tested carefully. This avoids
shipping a fake "frame margin" that merely delays every click.

## Build on Windows

Open PowerShell in this folder and run:

    geode build

If the build succeeds, Geode CLI normally places the `.geode` package in the game's
`geode/mods` folder when the game profile is configured. Otherwise copy the generated
`.geode` from the `build` folder into:

    D:\juegos\steam\steamapps\common\Geometry Dash\geode\mods

Restart Geometry Dash and enable Frame Margin in Geode.

## Target

- Windows
- Geometry Dash 2.2091
- Geode SDK 6.1.0
