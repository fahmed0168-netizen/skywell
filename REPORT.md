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

# v1.1.0 - the mechanic rebuilt against the real rules

The first build had the wrong mechanic: it was a vertical shaft you bounced up by tapping, and the
backflip only added height in the air. The real game clings. This build replaces the controller.

| rule | how it is implemented | measured |
|---|---|---|
| arrive at a wall, you stick | on contact the climber is placed on the wall face, velocity zeroed, and holds | crossing ends on the far wall with vx=vy=0 |
| tap jumps across to the other wall | press starts a charge, release fires; direction is away from the current wall | a full hold crosses in 0.53 s |
| hold longer = higher and further | 0.42 s of hold maps vx 8->14 m/s and vy 9->15 m/s | tap arrives 1.76 m below where it left; full hold gains 2.82 m |
| cling too long and you slide | after 2.4 s on a wall the climber slides down at 2.6 m/s | holds position for 2 s, drops 1.0 m by 4 s |
| tap in the air = backflip | reverses horizontal velocity and adds a 12 m/s push; you land back on the wall you came from | peak 4.98 m vs 2.63 m for the same jump without it, 1.89x |
| quick double tap climbs the same wall a little | the same reversal, fired early, returns you to the same wall | back on the same wall, 0.09 m higher |
| mistime and you fall | a weak jump arrives below where it left, and falling 5.4 m below the camera ends the run | short tap arrives 1.76 m lower |
| one backflip per air time | flipsLeft is reset only on a wall contact | a second tap in the same air time does nothing |

`--selftest` is now 82 checks, 0 failed, and every row above is one of them.

## Scoring, and what is actually known

The sources say: height is what the game is about ("get the monkey as high as possible"), coins are
placed just out of reach and are "well worth adding up to your score" (Pocket Gamer), and coins buy
characters and gifts at 100 coins each (Level Winner). The unit shown on the original's HUD is not
established by any source I could read, and neither is the exact formula that combines height and
coins.

So this build shows height in metres as the run score, a coin count for the run, and a saved coin
total, and the high score is the height. That is a defensible reading of the sources, not a copy of
a formula I could not verify. If the original shows a different unit or adds coins into the score
number itself, this is the part to correct.

## Measured from the reference footage (v1.3.0)

Source: the user's own 1:58 screen recording, jungle clip, 127 frames at 12.5 fps (360x640).
Method: every frame extracted, the climber tracked by colour and the 10 m marker line tracked by
its dash row, both read against a pixel grid overlay on single frames.

| what | measured |
| --- | --- |
| climber | 37 x 33 px = 10.3% of width, 5.2% of height |
| peg | 22 x 63 px = 6% of width, 9.8% of height |
| painted height digit | ~30 px tall, one marker line on screen at a time |
| camera scroll while climbing | 14.3 px/frame (179 px/s), easing to 0 in ~14 frames |
| world scale | ~70 px per metre, so one screen height is about 9 m |
| wall hold | at least 5.3 s (frames 46-112) with no slide |
| charge indication | none visible: no gauge, no crouch, no squash |
| rise per jump | NOT measured: the camera follows continuously, so the climber's screen y only swings 16 px, and both trackers lose him during tumbles |

The controller was not changed on the strength of this, because the one number that would justify a
change, the rise per jump, is the one that could not be measured.
