# Audio licences

Every sound in SKYWELL is a real recording, not a synthesised one. Each line names the file, the
author, where it came from, the licence read on that page before downloading, and what was done
to it. The recordings are compiled into the exe by `tools/embed_audio.py`; the converted 44.1 kHz
mono 16-bit PCM is what ships, and `tools/make_audio.sh` is the exact conversion.

| shipped as | from | author | source page | licence | edit |
|---|---|---|---|---|---|
| ui-click.wav | switch9.wav | Kenney | https://opengameart.org/content/51-ui-sound-effects-buttons-switches-and-clicks | CC0 1.0 | trimmed to 0.28 s, 60 ms fade out |
| kick.wav | bfh1_rock_hit_01.ogg | rubberduck | https://opengameart.org/content/75-cc0-breaking-falling-hit-sfx | CC0 1.0 | trimmed to 0.22 s, fade out |
| flip.wav | whoosh2_0.wav | pyranostudios | https://opengameart.org/content/air-whoosh | CC0 1.0 | leading silence removed, trimmed to 0.55 s, fade out |
| land.wav | bfh1_hit_02.ogg | rubberduck | https://opengameart.org/content/75-cc0-breaking-falling-hit-sfx | CC0 1.0 | trimmed to 0.55 s, fade out |
| die.wav | bfh1_rock_breaking_01.ogg | rubberduck | https://opengameart.org/content/75-cc0-breaking-falling-hit-sfx | CC0 1.0 | trimmed to 1.10 s, fade out |
| best.wav | bell_ding1.wav | PWL | https://opengameart.org/content/bell-dingschimes | CC0 1.0 | trimmed to 1.30 s, fade out |
| ambience.wav | short wind sound.wav | remaxim | https://opengameart.org/content/short-wind-sound | CC0 1.0 | two copies crossfaded over 0.6 s into a 7.87 s loop |

All seven are CC0 1.0 (public domain dedication): no attribution is required, and this file is
the record of where they came from rather than an obligation.

## Loop seam

The ambience bed is the 4.24 s wind recording laid against itself with a 0.6 s crossfade, which
gives a 7.87 s file whose seam is inside the crossfade rather than a step. It plays at 0.35 gain
under the menu and the run.

## Nothing else

There is no music, no generated tone anywhere in the game, and no audio from the reference game
or from any other game. A missing recording would be a missing sound: `--audiotest` lists exactly
what loaded, and the mixer has no synthesiser to fall back on.
