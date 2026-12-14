# SKYWELL - build report

## What it is

A vertical climbing arcade game: kick off the walls alternately to go up, tap again in the air to
backflip for extra height, dodge what is bolted to the walls, and try not to fall out of the
bottom of the frame. Height in metres is the score. The reference the request named is Wall
Kickers by Kumobius; nothing from that game is in this one. The mechanic family is the same, the
code, the art (boxes and colours generated in code) and the sounds (CC0 recordings listed in
`assets/LICENSES.md`) are not.

Built on the platform, UI, audio and renderer layers of the existing `tag-game` project, with the
tag gameplay removed. That layer is the part already proven on this machine: a Win32 window with
a real title bar, resize border and fullscreen, DPI-aware client-pixel mouse input, a menu driven
by a real mouse with draggable sliders and APPLY, config persistence with clamping, a software
mixer with a waveOut backend, a one-shader batched box renderer, and a selftest harness.

## The game, in numbers

| thing | value |
|---|---|
| shaft width | 8 m between the wall faces |
| wall kick | 13 m/s away, 11 m/s up |
| backflip | +7 m/s vertical on top of whatever you had, one per air time |
| gravity | 26 m/s^2, fall speed capped at 22 m/s |
| slide | 3 m/s down while you hang on a wall |
| crossing | 0.56 s from one wall to the other |
| one wall kick | 2.1 m of height; 3.0 m with a backflip |
| rhythm | 3.1 m/s average climb measured over 45 s |
| hazard spacing | at least 3.2 m apart, none in the first 10 m |
| chunk | 10 m tall, generated as you climb, released 40 m below you |
| camera | follows upward only; falling more than 5.8 m below the centre ends the run |

Hazards: wall spikes, a spinning blade that sweeps across the shaft, a beam that blinks across
the shaft (the emitters are always visible, so it is never a surprise), and spikes that stab out
of a wall and retract. Density rises with height (0 hazards in the first chunk, then 1, 2, 2,
then 3 per chunk); past that the animation speeds up instead, because a shaft packed with
hazards stops being readable.

## What was run, not assumed

All of this is the shipped Windows exe, executed under wine 12.0 with Mesa llvmpipe as the
OpenGL driver, on a virtual display.

- **`--selftest`: 79 checks, 0 failed.** Includes: kick direction and speed, crossing time, one
  wall kick's height with and without a backflip, one backflip per air time, spin returns upright,
  slide speed, gravity and fall cap, determinism over 900 chaotic steps, generator determinism and
  per-seed variety, hazard bounds and spacing, beam pulsing, saw sweep range, piston extension and
  its non-lethality when retracted, spike collision at the face and safety 1.2 m away, chunk
  generation and release, score flooring and best-score replacement, config round trip, config
  clamping of out-of-range and NaN values, menu row hit tests, slider value/handle maths, all seven
  embedded recordings present and correctly formatted, and two climb simulations.
- **`--inputtest 8` at 800x600: PASS.** The game posted 49 real `WM_KEYDOWN`/`WM_KEYUP` messages at
  its own window; the game saw 8 kicks and climbed 15 m. That is the Win32 message path, not a
  scripted call into the controller.
- **`--shots`: 10 frames from the real exe** at 1280x720, in `screenshots/`: the menu over the
  living well, the climb at 4, 8, 13, 16 and 21 m, and the game-over screen. Draw calls stay
  between 8 and 44.
- **`--bench 120` at 1280x720: 6.44 ms average per frame (155 fps), 17.1 ms worst** on llvmpipe,
  which is a software rasteriser on the CPU. Not a GT 210 measurement.
- Audio: the mixer opens, all seven recordings load from inside the exe, and the device is
  reported honestly as absent in this environment (`waveOutGetNumDevs = 0`), so the sounds were
  verified as loaded and mixed, not as heard.

## What is NOT verified

- **Real Windows and real hardware.** Everything above is wine on a Linux box with a software GL
  driver. The game has not been run on Windows, and not on a GT 210 / Core 2 Duo E8400. The
  renderer is deliberately small (one shader, merged static box geometry per chunk, no shadows,
  no post-processing, 8 to 44 draw calls), but that is a design choice, not a measurement on his
  card.
- **Feel.** No human has played it. Whether the rhythm is satisfying, whether the backflip window
  is forgiving enough, and whether the hazard density is fair are the player's call, and the
  numbers above are the only evidence.
- **The auto-player is blind.** It only looks at the arc it has already committed to. It dies
  around 15 to 21 m, which is a limit of the bot, not of the game: a human sees a spike on the
  wall ahead and kicks earlier, flips later, or waits on the wall.
- **Audio on his machine.** waveOut exists on Windows; here there is no device.
- **Fullscreen.** Inherited from the tag-game platform layer and untouched, but not exercised in
  this build's captures.

## Known rough edges

- The top of the shaft reads as a dark opening: the sky is the fog colour and there is no cap
  geometry above the camera.
- The beam is drawn as a slab across the shaft, which at a glance can read as a pink floor.
- `--shots` and `--bench` run the same auto-player, so both stop when it dies.
