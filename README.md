# SkiFree — C rewrite

A from-scratch reimplementation in C99 + SDL2 of Chris Pirih's classic
**SkiFree** (the abandoned `ski32.exe`, v1.04). Runs on Windows and Linux.

This is a clean reimplementation of the mechanics, written against the
behavior of the original game. All credit for the game design and artwork
goes to **Chris Pirih**.

## Layout

```
src/ski.c               the whole game (C99 + SDL2)
assets/bmp_1..89.bmp    the original sprites (artwork (c) Chris Pirih)
assets/font.bmp/.txt    proportional HUD font atlas
Makefile                the only build script
```

## Building

```
make
```

- **Linux**: needs `libsdl2-dev` (Debian/Ubuntu) or `SDL2-devel` (Fedora).
- **Windows (msys2)**: needs `mingw-w64-x86_64-SDL2`; use `mingw32-make`.

That produces `build/skifree` (`.exe` on Windows). Keep `assets/` next to
the executable (the game also checks the parent directory). High scores are
stored per user (`%APPDATA%\ski\skifree\` or `~/.local/share/ski/skifree/`).

## Controls

| Key            | Action                                    |
|----------------|--------------------------------------------|
| Left / Right   | turn (press again to turn harder / stop)  |
| Down           | point straight downhill                   |
| Up (hold)      | walk back uphill                          |
| NumPad 1–9     | direct heading                            |
| **F** (hold)   | fast mode — the classic yeti escape       |
| Left / Right (in the air) | flip for style points          |
| Mouse click    | steer toward that side of the screen      |
| H              | high-score tables (press again to cycle)  |
| F2             | restart                                   |
| F3             | pause / resume                            |

## The mountain

Three courses sit below the start, marked by signs: **Slalom** (timed gates,
+5 s per missed gate), **Tree Slalom** (timed tree gates), and **Freestyle**
(moguls and rainbow ramps — rack up style points between start and finish).
Ski between the courses for free-range skiing: trees, rocks, stumps, novice
skiers, snowboarders, a sled kid, a dog, a chairlift... and the odd secret.

Terrain matters: pale **slick patches** send you sliding fast with no
steering; chewed-up **crud snow** drags you down to a crawl.

Top-5 high scores per course are kept under your user name — press **H**
in game to browse the tables.

At **2000 m** the yeti comes for you. He is faster than you. He is not faster
than the F key. If he wins, F2 restarts; outrun him long enough and he gives
up — until the next 2000 m. Climbing back up past the start is also
inadvisable: the summit has a guard.

## Implementation notes

- Fixed-timestep game loop at 25 Hz (the original's `SetTimer` period is
  40 ms) with vsync rendering; sprites draw with white as the transparent
  color, matching the original's white slope.
- Player physics comes from the original's skier state table: world scale
  16 px = 1 m, velocities in integer px/frame, and every acceleration is
  exactly +/-1 px/frame per frame. Per-state targets (vy/vx): down 16/0,
  slight turn 12/1, steep turn 6/4, traverse 0/8, stand 0/0; fast mode (F)
  raises the downhill cap to 20-24 px/frame. Top speed is therefore 25 m/s
  (37 m/s with F), matching the original HUD.
- The skier pose table was recovered by pixel-analysis of the original
  sprites: they form **interleaved mirror pairs** (2/5, 3/6, 4/7, 9/8,
  11/10), not a left block and a right block. Sprite 1 is the straight-down
  pose (front view — the skier descends toward the camera) and 17 is the
  airborne pose; the turn fan is 7 states, stand→traverse→diagonal→down,
  with the upright "glide" poses (10/11) shown for slow traverses.
- World generation matches the algorithm recovered from the original exe's
  disassembly: objects spawn one at a time just off-screen (60 px past an
  edge), and the live-object budget grows with distance descended, so the
  summit is sparse and the slope fills in as you go. The three courses are
  spawn *regions* at the original's coordinates — slalom x [-576,-320] to
  8640 px, freestyle x [-160,160] and tree slalom x [320,512] both to
  16640 px (2000 m — the yeti's doorstep) — each with its own type table:
  freestyle rolls 30% moguls / 20% ramps, tree slalom is dense trees with
  the occasional dog, the slalom strip gets only ice patches. Sub-mixes are
  the original's too: trees 6:1:1 small/dead/big, rocks 3:1 rock/stump,
  moguls 2:1 small/large. Fixed furniture (signs, banners, gates, lift) is
  placed at reset and never culled.
- Flat ground markings (ice, moguls, ramps, decals) render in an underlay
  pass so they never occlude skiers; the yeti always draws on top.
- Mouse control works like the original: the skier steers toward the
  pointer after any mouse input; pressing an arrow key hands control back
  to the keyboard.
- HUD text uses a white-on-black font atlas whose brightness becomes
  per-pixel alpha at load, so antialiased glyph edges blend cleanly when
  tinted; a small built-in pixel font is the fallback if the atlas is
  missing.
