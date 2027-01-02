/* the offline manual of ENGELBERT */
#pragma once
#include "SwtdHelp.h"

static const swtd::ManLine kManual[] = {
    { 'P', "A harp, played by a marble angel. Every string is calculated while you play, set by measurements of real harps. No samples.", "" },
    { 'H', "Your first glissando in 10 seconds", "" },
    { 'R', "STEP 1 Switch WHITE KEYS on", "Now the white keys are the harp's strings, C D E F G A B, tuned by the pedals." },
    { 'R', "STEP 2 Slide", "Pull a finger over the white keys. No wrong notes, whatever scale the tablet shows. Or drag across the strings with the mouse." },
    { 'R', "STEP 3 Pick another scale", "Click its name on the tablet. PENTA and DREAM are the classic harp glissandos: some strings sound the same as their neighbour." },
    { 'R', "STEP 4 Play a chord", "SAG rolls it from below, the way hands do on a harp." },
    { 'H', "The pedals", "" },
    { 'P', "A real harp has seven strings in every octave and seven pedals. D C B stand on the left, E F G A on the right, and each one makes its strings flat, natural or sharp. The tablet shows them for every scale. Click one to move it: that makes your own scale, MY PEDALS.", "" },
    { 'R', "SCALE", "On: every key takes the nearest string of the scale. Off: all twelve tones." },
    { 'R', "WHITE KEYS", "The white keys are the seven strings, the black ones are silent. It switches SCALE on." },
    { 'H', "Two harps", "" },
    { 'R', "CONCERT", "The big one with the low strings." },
    { 'R', "CELTIC", "A small folk harp, thinner and more wooden." },
    { 'R', "OCTAVE", "0, -1 or -2: everything you play sounds that many octaves lower." },
    { 'H', "Playing", "" },
    { 'R', "Let go", "A harp has no dampers. RING at 100 lets every string sing until it is done, further down a hand returns to it. The sustain pedal keeps the hand away." },
    { 'R', "Mod wheel, pressure", "Bisbigliando, the whispering tremolo: the strings you hold are brushed again and again, very softly." },
    { 'R', "SAG", "How your hands fall on the strings: off, light, medium, heavy. It remembers your choice." },
    { 'R', "TAPE", "Recorded on tape: warmer, darker, loud moments bend softly. No hiss, no crackle." },
    { 'H', "MPE keyboards", "" },
    { 'P', "Switch MPE on and set the keyboard's bend range to 48. Every string bends on its own.", "" },
    { 'H', "Another tuning", "" },
    { 'P', "ENGELBERT follows M1CR0 and every other MTS-ESP master.", "" },
    { 0, nullptr, nullptr },   /* the end: without it the manual reads on behind the list */
};
