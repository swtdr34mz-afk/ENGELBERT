/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (ENGELBERT) */
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "Player.h"
#include "Pedals.h"
#include "SwtdMidiLearn.h"
#include "SwtdTuning.h"

namespace ebp {
enum Param { HARP, FINGER, WARM, WOOD, RING, HALO, LIFE, TOUCH, WIDTH, STAGE, ROOM, SIZE, TAPE, OCT, VOL, SAG, MPE, SCALE, WHITE, KIND, ROOT, PED, NPARAM = PED + 7 }; // PED: the seven pedals, C first, for a scale of one's own
inline bool isSwitch(int p) { return p == MPE || p == SCALE || p == WHITE; }
inline bool isChoice(int p) { return p == HARP || p == TAPE || p == OCT || p >= SAG; }
inline const char *noteName(int pc) { static const char *const N[12] = { "C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" }; return N[((pc % 12) + 12) % 12]; }
juce::String shownAs(int param, float value);
inline bool ofTheSound(int p) { return p < VOL; }        /* SAG, the scale and the pedals belong to the piece and the way one plays, not to the sound */
struct Def { const char *id, *name; float lo, hi, def; };
/* the start values = INIT = the approved listening example */
inline const Def DEF[NPARAM] = {
    { "harp", "HARP", 0, 1, 0 }, { "finger", "FINGER", 0, 1, .50f }, { "warm", "WARM", 0, 1, .50f }, { "wood", "WOOD", 0, 1, .50f }, { "ring", "RING", 0, 1, .85f }, { "halo", "HALO", 0, 1, .50f }, { "life", "LIFE", 0, 1, .50f }, { "touch", "TOUCH", 0, 1, .50f },
    { "width", "WIDTH", 0, 1, .62f }, { "stage", "STAGE", 0, 1, .40f }, { "room", "ROOM", 0, 1, .30f }, { "size", "SIZE", 0, 1, .45f }, { "tape", "TAPE", 0, 3, 0 }, { "oct", "OCTAVE", 0, 2, 0 }, { "vol", "VOLUME", -30, 12, 0 },
    { "sag", "SAG", 0, 3, 1 }, { "mpe", "MPE", 0, 1, 1 }, { "scale", "SCALE", 0, 1, 1 }, { "white", "WHITE KEYS", 0, 1, 0 }, { "kind", "SCALE KIND", 0, pedals::NKINDS - 1, pedals::MAJOR }, { "root", "ROOT", 0, 11, 3 },
    { "ped_c", "PEDAL C", 0, 2, 1 }, { "ped_d", "PEDAL D", 0, 2, 1 }, { "ped_e", "PEDAL E", 0, 2, 0 }, { "ped_f", "PEDAL F", 0, 2, 1 }, { "ped_g", "PEDAL G", 0, 2, 1 }, { "ped_a", "PEDAL A", 0, 2, 0 }, { "ped_b", "PEDAL B", 0, 2, 0 } };
struct Set { int p; float v; };
struct Preset { const char *name; std::vector<Set> set; };
inline const std::vector<Preset> &presets()
{
    static const std::vector<Preset> p {
        { "INIT", { { SCALE, 1 } } },
        /* played with the flesh of the finger in a chapel: every string nobody touches answers */
        { "CHOIR LOFT", { { FINGER, .27f }, { WARM, .60f }, { WOOD, .40f }, { RING, 1 }, { HALO, .82f }, { LIFE, .55f }, { TOUCH, .42f }, { WIDTH, .72f }, { STAGE, .55f }, { ROOM, .52f }, { SIZE, .74f }, { TAPE, 1 } } },
        /* a small harp on the knee, near and wooden, the hand returns to the strings */
        { "ON THE KNEE", { { HARP, 1 }, { FINGER, .60f }, { WARM, .46f }, { WOOD, .66f }, { RING, .72f }, { HALO, .44f }, { LIFE, .68f }, { TOUCH, .58f }, { WIDTH, .50f }, { STAGE, .34f }, { ROOM, .16f }, { SIZE, .30f } } },
        /* nails, a dry room, an old dark tape, an octave down */
        { "FALLEN ANGEL", { { FINGER, .80f }, { WARM, .66f }, { WOOD, .74f }, { RING, .58f }, { HALO, .34f }, { LIFE, .85f }, { TOUCH, .64f }, { WIDTH, .46f }, { STAGE, .22f }, { ROOM, .20f }, { SIZE, .38f }, { TAPE, 3 }, { OCT, 1 } } } };
    return p;
}
constexpr int DRAWN = 18;                                   /* strings on the panel. The highest is on the left, F5; the last one is C3. What lies outside sounds on the string an octave nearer */
inline int drawn(int step) { while (step < 28) step += 7; while (step > 45) step -= 7; return 45 - step; }
}
class EngelbertProcessor : public juce::AudioProcessor, public swtd::MidiLearnHost
{
public:
    swtd::MidiLearn midiLearn;
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    EngelbertProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "ENGELBERT"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    bool supportsMPE() const override { return true; }
    double getTailLengthSeconds() const override { return 12.0; }
    int getNumPrograms() override { return (int)ebp::presets().size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int i) override { return i >= 0 && i < getNumPrograms() ? ebp::presets()[(size_t)i].name : ""; }
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;
    juce::RangedAudioParameter *param(int p) const { return params[p]; }
    float value(int p) const { return raw[p]->load(); }
    int whole(int p) const { return juce::roundToInt(value(p)); }
    pedals::Set setting() const;                                        /* how the pedals stand */
    /* for the picture */
    float swing(int string) const { return shown[string].load(); }      /* how wide a drawn string swings, 0 .. 1 */
    int beat() const { return blocks.load(); }                          /* counts the blocks: a host that stops asking for sound leaves everything else as it was */
    void finger(int string, float vel);                                 /* a string of the picture, plucked with the mouse */
    juce::String userName() const { const juce::ScopedLock l(nameLock); return user; }
    void setUserName(const juce::String &n) { const juce::ScopedLock l(nameLock); user = n; }
    double uiScale = 0.0;
    std::atomic<int> program { 0 };
    juce::AudioProcessorValueTreeState apvts;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handle(const juce::MidiMessage &);
    void press(int key, float vel, int ch); void lift(int key); void land();     /* land: the keys that went down in the same moment, from below */
    void pluck(int note, int step, float vel, int ch, bool free); void letGo(int note);
    void silence(bool atOnce); void choose(); void controls(bool atOnce = false); void render(float *, float *, int); void whisper(int);
    float loose() const;                                                /* how firmly the hand returns to a string that was let go */
    float bendOf(int note) const;
    eb::Player player; swtd::Tuning tuning; core::Rng dice;
    struct Key { bool on = false, down = false; int note = 0, step = 0, ch = 1; float vel = 0, hurry = 0, press = 0; } key[128];     /* on: its string is held (by the key or by the pedal) */
    struct Note { int holders = 0, ch = 0, step = 0; bool free = false, hush = false; float fixed = 0, top = 0, vel = 0; } note[128];                       /* free: nobody holds it, the hand may return; hush: the host wants silence */
    struct Due { double at; int key, note, step, ch; float vel; bool done; } due[64]; int nDue = 0;                                             /* what SAG puts off */
    struct Fresh { int key; float vel; int ch; } fresh[32]; int nFresh = 0;
    double now = 0, lastPress = -1e9, lastDue = -1e9;                   /* samples */
    bool pedal = false; float bendAll = 0, bend[17] {}, pressure[17] {}, wheel = 0, vol = 1; int untilControls = 0, octNow = 0; unsigned mask = 0xFFF; eb::Voicing voice; eb::Settings set;
    juce::RangedAudioParameter *params[ebp::NPARAM] {}; std::atomic<float> *raw[ebp::NPARAM] {};
    std::atomic<float> shown[ebp::DRAWN] {}; std::atomic<int> blocks { 0 };
    juce::AbstractFifo mouse { 64 }; struct Touch { int string; float vel; } touches[64];
    juce::CriticalSection nameLock; juce::String user; std::vector<float> L, R;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EngelbertProcessor)
};
