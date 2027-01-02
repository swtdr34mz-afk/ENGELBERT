/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (ENGELBERT) */
/* A marble angel plays a golden harp under a lintel of dark marble; on the left a board with twelve knobs of the same marble, on the right a tablet with the pedals.
 * Everything at rest is one picture (tools/design/compose.py). What sounds is drawn: the strings swing as spindles of light, behind her near hand.
 * The strings can be plucked and strummed with the mouse. */
#pragma once
#include "../common/SwtdPicture.h"
#include "PluginProcessor.h"
#include "Pictures.h"
#include "SwtdKofi.h"
#include "SwtdHelp.h"
#include "SwtdGrip.h"
#include "SwtdWelcome.h"
#include "SectionZoom.h"

namespace eb_ui {
class Panel;
/* one light: cut out of the lit picture, laid over the dark one, as strong as it shines */
struct Lamp { juce::Image light; juce::Rectangle<float> box; float v = 0, shown = 0; void draw(juce::Graphics &, float level) const; bool towards(float to, float dt, float up, float down); };
class Control : public juce::Component      /* a knob, and the ring of light around it as far as it is turned */
{
public:
    Control(Panel &p, int index, int param);
    void paint(juce::Graphics &) override;
    bool hitTest(int, int) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void mouseEnter(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override;
    static constexpr int SIDE = 118; static constexpr float RING = 42.6f, HIT = 50;
    const int index, param; float drawn = -1;
private:
    void make(float value);
    Panel &panel; float start = 0; bool open = false; swtd::Grip grip; juce::Image body; double madeFor = 0; std::vector<float> plain; int plainN = 0;
};
class Bead : public juce::Component         /* a switch in the head line: a ring that glows */
{
public:
    Bead(Panel &p, int index, int param, int width);
    void paint(juce::Graphics &) override; void step(float dt);
    void mouseDown(const juce::MouseEvent &) override;
    void mouseEnter(const juce::MouseEvent &) override { repaint(); }
    void mouseExit(const juce::MouseEvent &) override { repaint(); }
    bool on() const;
    const int index, param; Lamp lamp;
private:
    Panel &panel;
};
class Word : public juce::Component         /* on the tablet: one of several words glows */
{
public:
    Word(Panel &p, int index, int param, int value);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseEnter(const juce::MouseEvent &) override { repaint(); }
    void mouseExit(const juce::MouseEvent &) override { repaint(); }
    void step(float dt);
    bool on() const; const int index, param, value; Lamp lamp;
private:
    Panel &panel;
};
class Pedals : public juce::Component       /* the scale, and how the seven pedals stand for it */
{
public:
    explicit Pedals(Panel &p) : panel(p) { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
    void paint(juce::Graphics &) override;
    bool hitTest(int x, int y) override { return who({ x, y }) != NOBODY; }
    void mouseDown(const juce::MouseEvent &) override;
    void mouseMove(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override { hover = NOBODY; repaint(); }
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void step();
    enum { NOBODY = -1, NAME = 7, KEY = 8 }; int who(juce::Point<int>) const;      /* 0..6: a pedal, C first */
    static juce::Point<float> place(int letter);
private:
    void menu(bool roots); void push(int letter, int by); int seen = -1, hover = NOBODY; float split = 0; Panel &panel;
};
class Strings : public juce::Component
{
public:
    explicit Strings(Panel &p) : panel(p) { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
    void paint(juce::Graphics &) override;
    bool hitTest(int x, int y) override { return at({ (float)x + (float)getX(), (float)y + (float)getY() }) >= 0; }
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void step(float dt); void fit();
    static int at(juce::Point<float>);       /* the string there, panel units; -1: none */
    float swing(int i) const { return v[i]; }
private:
    static constexpr int WIDE = 3; struct Strip { juce::Image im; juce::Rectangle<float> box; }; Strip strip[ebp::DRAWN][WIDE]; float v[ebp::DRAWN] {}, shown[ebp::DRAWN] {}; float lastX = 0; juce::int64 lastT = 0; float phase = 0; Panel &panel;
};
class Help : public swtd::HelpButton { public: using swtd::HelpButton::HelpButton; void paint(juce::Graphics &) override; };
class Cup : public swtd::KofiButton { public: void paint(juce::Graphics &) override; };
class Panel : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1500, H = 960;
    explicit Panel(EngelbertProcessor &);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void step(int dir);
    void askName();
    juce::String at(juce::Point<int>) const;
    juce::String soundName() const { const auto u = proc.userName(); return u.isNotEmpty() ? u : proc.getProgramName(proc.program); }
    void fit(double scale);
    static std::vector<szoom::Section> sections();
    void show(int p); void say(const juce::String &t, double ms = 1300);
    void choose(int param, int v);
    void tick(float dt);
    juce::Font font(float h, float kern = 0) const { return juce::Font(juce::FontOptions(face)).withPointHeight(h).withExtraKerningFactor(kern); }
    float wide(const juce::String &t, float h, float kern) const { return juce::GlyphArrangement::getStringWidth(font(h, kern), t) - kern * h; }
    void hotText(juce::Graphics &, const juce::String &, juce::Point<float> middle, float height, float kern, float level, float most = 1e6f) const;      /* writing that glows */
    void write(juce::Graphics &, const juce::String &, juce::Point<float> middle, float height, float kern, float most = 1e6f) const;      /* centred on its capitals */
    void sign(juce::Graphics &, juce::Point<float> at, int kind, float size, bool hot) const;      /* flat, natural, sharp */
    EngelbertProcessor &proc;
    juce::OwnedArray<Control> controls; juce::OwnedArray<Bead> beads; juce::OwnedArray<Word> words;
    Strings strings; Pedals pedals;
    float quiet = 0;                                                    /* seconds since the host last asked for sound */
    Cup kofi; Help help { "engelbert" };
    juce::Image back; pics::Rgb dark, lit; double px = 0; juce::Typeface::Ptr face;
private:
    void timerCallback() override;
    void menu(); void done(bool keep);
    struct Glow { juce::String key; juce::Image im; uint32_t used = 0; }; mutable Glow glows[14]; mutable uint32_t glowClock = 0;
    juce::TextEditor entry; int shown = -1; juce::String seen, note; double noteEnd = 0, last = 0; int beatSeen = -1;
};
}
class EngelbertEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit EngelbertEditor(EngelbertProcessor &);
    ~EngelbertEditor() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff0b0907)); }
    void resized() override;
    void sharp() { stopTimer(); nearBefore = 0; timerCallback(); }
    eb_ui::Panel panel;
    szoom::Driver zoom;                      /* (after the panel: gone before it) */
    juce::Component *welcomeCard() const { return card.get(); }
private:
    void timerCallback() override;
    std::unique_ptr<swtd::Tips> tips; std::unique_ptr<swtd::ValueEntry> values; std::unique_ptr<welcome::Card> card; double nearBefore = 0;
    double wanted() const;
    EngelbertProcessor &proc; bool ready = false;
    swtd::SoftWindow softWindow { *this };      /* Windows: drawn in software (SwtdPicture.h) */
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EngelbertEditor)
};
