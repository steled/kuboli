# ADR 0016: UI architecture, figure and simulator

Status: accepted (2026-10-17)

## Context
Phase 6 requires:
- development in the PC simulator first
- a reproducible image pipeline (`assets/` → `tools/` → C arrays)
- AMOLED rules: dark background, no burn-in, screen off, night mode
- large touch areas and use without reading
- interfaces for screen off and waking, so that phase 8 (power) follows without rework

Constraints:
- display 480 × 480 with rounded corners (radius > 20 px, measured later ~78 px, [hardware.md](../hardware.md))
- LVGL 9.5 ([ADR 0012](0012-lvgl-v9.md))
- game core `pet_core` ([ADR 0015](0015-spielkern-modell.md))

Decided by the user on 2026-10-17:
- **A figure made of shapes, animated live.** Kuboli is built from LVGL objects like the logo (`branding/kuboli-symbol.svg`): a rounded cube with a gradient, a highlight, eyes, a mouth. Blinking, breathing, expressions and the size per life stage are animations, not image sequences.
- **Main screen with a button bar at the bottom:** four round buttons (feed, play, wash, sleep), 88 px, clear of the corners. Each button has the colour of the need it fills. So the moon is yellow like the lightning bolt, because sleeping charges energy (user, 2026-10-17).
- **Needs shown twice:**
  - at the top four symbols with a fill level (apple, lightning bolt, star, drop); below 30 % they pulse gently
  - in addition Kuboli shows a low need with its face and a thought bubble with the symbol

## Options (technology)
- write the UI directly against the board drivers
- **the UI as a component of its own, `ui`, with a narrow platform interface** that runs the same on the board and in the simulator

## Decision
- **`components/ui`** holds the screens, the figure and the animations. It depends only on LVGL and `pet_core` (and `texts`), not on ESP-IDF.
  - The platform passes a structure `ui_platform_t` with callbacks: set brightness, display on/off, current UTC time, play a sound. Added 2026-10-21: an optional `trace` reports UI events as a text line ("pin wrong 2"); on the board they are in the serial output (used by the board self-test), in the simulator the scenes check them.
  - The board and the simulator implement these callbacks each on their own.
  - Texts for the child (speech bubble, e.g. "I need to rest.") never come alone: a symbol (e.g. the crossed-out ball), Kuboli's face and a sound carry the same message, so that children who cannot read yet understand it (user, 2026-10-17).
  - Screen off and waking go through `ui_set_screen_on()` and an inactivity timer in `ui`. Phase 8 builds on this, e.g. with light sleep.
- **Simulator** in `simulator/`:
  - A CMake project for the host with LVGL from its git tag, fixed to the commit hash.
  - Two modes: an **SDL window** for development and a **headless mode** that renders fixed scenes as image files. The latter gives reproducible screenshots, also in the CI. A virtual finger replays gestures there too (e.g. pulling the apple to Kuboli); the scenes check the result in the game core and fail in the CI if it is wrong.
- **Image pipeline** for symbols:
  - SVGs in `assets/icons/` are rendered by `tools/assets/build_icons.py`, in a venv with fixed versions of `cairosvg`, `pypng` and `lz4`.
  - LVGL's own converter `scripts/LVGLImage.py` from LVGL 9.5.0 turns them into C arrays in `components/ui/assets/`.
  - The generated files are checked in, so that the firmware build does not need the pipeline. The CI generates them again and checks that nothing differs.
- **AMOLED rules:**
  - Black background.
  - The screen goes off after 30 s without a touch, **after 10 s while Kuboli sleeps** (user, 2026-10-17).
  - Waking: while Kuboli is awake, a touch, shaking or a key wakes it. **While Kuboli sleeps (night or nap), only a key wakes it** (user, 2026-10-17). The waking touch never triggers an action.
  - **Controls fade out** (user, 2026-10-17): after 8 s without a touch the buttons and fill bars fade out, only Kuboli stays. A low need stays as a pulsing symbol. A tap fades them in again, without an action.
  - Static bright areas are avoided: Kuboli breathes and moves slightly, the buttons are dark with a coloured rim.
  - Night mode during the night rest: brightness 20 %, Kuboli sleeps.
- **Themes and children's menu** (user, 2026-10-19): a theme only swaps the body's colours or adds parts that, like the face, are made of LVGL shapes (round ears, hamster cheeks, little teeth, nose, whiskers, floppy ears, tongue). Pointed ears are drawn by a callback of their own as triangles (`lv_draw_triangle`), so that all ears turn with the face when Kuboli falls over, without a transformation (that would need a layer, more than LVGL's 64 KB heap at the time). The children's menu (`ui_kids.c`) opens from the star counter at the top in the middle; battery and hourglass stand to its left and right. It shows every theme as a small still picture (`ui_kuboli_preview()`), locked ones under a dark veil with the price. An earned star waits large above Kuboli on a layer of its own above the fade-in layer, so that the very first tap counts. Memory: the open menu takes about 26 KB extra on the LVGL heap in the simulator (64-bit). On the board the 64 KB heap ran full at the first test: tiles clipped with rounded corners (`clip_corner`) need an intermediate layer each, LVGL waited endlessly for memory and the watchdog restarted. Since then no `clip_corner` tiles and an LVGL heap of 96 KB (`sdkconfig.defaults`, costs 32 KB of about 190 KB free internal RAM); the admin page shows use and peak.
- **Parents' menu** behind a 3 s long press ([ADR 0004](0004-zielgruppe-kinder.md)). In phase 6 only a placeholder, the contents followed later (time, UTC offset, night rest).

**Amendment 2026-10-24 (night light):** the platform has an optional callback `set_still(ctx, still)`. With it the UI reports a still picture with the panel lit. The firmware treats it like a dark screen (LVGL paused, the chip may sleep), and so does the simulator. During the still picture LVGL reads no touches; input comes only from the keys. The background tick keeps calling `ui_background_tick()`.

## Consequences
- New host dependencies on the development machine and in the CI: `cmake`, `ninja-build`, `libsdl2-dev`, `libcairo2`.
- The figure costs hardly any flash. The symbols cost a few KB per size.
- The frame rate is measured on the board (LVGL performance monitor) and reported.
- `ui` must not include IDF headers. The simulator build makes sure of that.
