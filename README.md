# ENGELBERT

A harp plugin, played by a marble angel. A concert harp and a small celtic one, seven pedals, glissandos on the white keys. Every string is calculated while you play, set by measurements of real harps, there are no samples inside.

VST3 for Windows, VST3 / AU / Standalone for Mac, VST3 / LV2 / Standalone for Linux.

![The panel](docs/panel.png)

Build it: `git clone --recursive`, then `cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release`.

## Where the numbers come from

The resonances in `src/Concert.h` and `src/Folk.h` were measured on recordings of the Versilian Community Sample Library (CC0) with `tools/measure.py`. No audio is in this repository or in the plugin.

## The font

Fraunces, SIL Open Font License (`res/gui/FRAUNCES-OFL.txt`).
