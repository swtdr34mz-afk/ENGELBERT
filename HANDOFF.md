# HANDOFF - ENGELBERT (harp, all calculated, marble angel on the panel)

## State (27.12.2026)
- Released as 1.0 by its own chain: the pull request merges when Windows, Mac and Linux are green, `auto-release` makes 1.0, the homepage's postman then puts up card, manual and Discord post by itself.
- Approved: sound ("klingt perfekt"), angel, the two new hands ("gut raus").
- The independent check (27.12.) found and this release has fixed: ? and cup off centre, LIFE 0 still took turns between two plucks, WHITE KEYS lit without a scale, the wheel over ALL TWELVE turned something unseen, the way back from a broken number asked for memory. Kept on purpose: the welcome card looks the same in every plugin, a preset change opens no automation gesture (as everywhere).

## Decisions
- The owner's own picture is the panel, not rebuilt. He first sent a larger, newly drawn version and took it back: the FIRST picture counts. Only the two hands and the far forearm come from the second one, they are drawn better there: four fingers on the near hand, all five on the far one (his words). Strings dead straight, knobs left, harp and tablet right.
- INIT: SCALE on, E flat major (as in the listening example and the draft), SAG LIGHT, TAPE OFF, OCTAVE 0. SAG is remembered on the computer.
- RING: 100 = a let go string rings on like on a real harp, below that a hand returns to it (`loose()`); the sustain pedal keeps the hand away.
- 18 strings are drawn: left F5, right C3, red = C. What lies outside swings on the string an octave nearer (`drawn()`). They can be plucked and strummed with the mouse.
- Pedals: `src/Pedals.h` finds the harpist's setting for every scale and root. D flat gypsy lacks one tone, a real harp cannot set it either. A click on a pedal makes MY PEDALS.
- Mod wheel and pressure = bisbigliando (`brush`). Bend: `Modes::bend`.

## Code
- `src/Harp.h` strings, `src/Player.h` both harps, stage, hall, WARM, tape, guard. `src/Concert.h`, `src/Folk.h`: made by `tools/measure.py harp|folk` and `tools/header.py` from VCSL (CC0). `Trim.h`, `TrimFolk.h`: `tools/even.py` (HARP=1 for the celtic one).
- `src/PluginProcessor`: `press`, `lift`, `due` (what SAG puts off), `whisper`. `src/PluginEditor`: `Control`, `Strings`, `Pedals`, `Word`, `Bead`; words and rings are cut out of the lit picture.
- Pictures: `tools/design/panel.py OUT.exr 200 40` (Blender, `pip install bpy`, about 15 minutes), then `tools/design/compose.py OUT.exr res/gui` (6 seconds) writes panel.jpg, lit.jpg, hand.png and `src/Keys.h`. The angel without strings: `tools/design/art/angel.jpg`.

## Learned
- Old strings across skin: never patch by hand. An inpainting network (LaMa, `lama.py`, big-lama.pt from the Sanster/models releases, torch 2.8) closes them, the outline comes from the picture's own colours.
- Every long resonance starts with a companion at zero, the short ones open over 1.4 ms, else the start clicks.
- What sounded synthetic: nothing between the partials, every pluck the same inside. `tools/alive.py` measures it.
- All Sound Off has to win over RING 100 (`Note::hush`).

## Tests
- `cmake -B build-tools -G Ninja -DEB_TOOLS=ON -DEB_FORMATS=VST3`, target `eb_test`, `xvfb-run -a .../eb_test DIR` (all) or `DIR panel` (pictures only); `paint_bench` for the drawing time. The standard's checks: `-DSWTD_STANDARD=ON`, target `StandardTest`; delete `~/.config/ENGELBERT` first, a remembered window size turns them red.

## Next
- Nothing open. Never tried here: a real FL Studio or Cubase session, the drawing time on Windows (Linux: 5 ms a picture at 1500 px).
