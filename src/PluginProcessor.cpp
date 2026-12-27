/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (ENGELBERT) */
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "WindowSize.h"
using namespace ebp;

static float tapeOf(float v) { const float a[] = { 0, .22f, .42f, .80f }; return a[juce::jlimit(0, 3, juce::roundToInt(v))]; }
juce::String ebp::shownAs(int p, float v)
{
    const int i = juce::roundToInt(v);
    if (p == HARP) return i ? "CELTIC" : "CONCERT";
    if (p == SAG) { const char *n[] = { "OFF", "LIGHT", "MEDIUM", "HEAVY" }; return n[juce::jlimit(0, 3, i)]; }
    if (p == TAPE) { const char *n[] = { "OFF", "LIGHT", "WARM", "DARK" }; return n[juce::jlimit(0, 3, i)]; }
    if (p == OCT) { const char *n[] = { "0", "-1", "-2" }; return n[juce::jlimit(0, 2, i)]; }
    if (isSwitch(p)) return v > .5f ? "ON" : "OFF";
    if (p == KIND) return pedals::LONG[juce::jlimit(0, pedals::NKINDS - 1, i)];
    if (p == ROOT) return noteName(i);
    if (p >= PED) { const char *n[] = { "FLAT", "NATURAL", "SHARP" }; return n[juce::jlimit(0, 2, i)]; }
    if (p == VOL) return (v > .05f ? "+" : "") + juce::String(v, 1) + " dB";
    return juce::String(juce::roundToInt(v * 100));
}
juce::AudioProcessorValueTreeState::ParameterLayout EngelbertProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int p = 0; p < NPARAM; p++) {
        auto &d = DEF[p]; const juce::ParameterID id { d.id, 1 }; const auto name = juce::String(d.name).toLowerCase();
        if (isChoice(p)) { juce::StringArray a; for (int i = 0; i <= (int)d.hi; i++) a.add(shownAs(p, (float)i)); l.add(std::make_unique<juce::AudioParameterChoice>(id, name, a, (int)d.def)); continue; }
        l.add(std::make_unique<juce::AudioParameterFloat>(id, name, juce::NormalisableRange<float>(d.lo, d.hi), d.def, juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([p](float v, int) { return shownAs(p, v); })
            .withValueFromStringFunction([p](const juce::String &t) { return t.getFloatValue() * (p == VOL ? 1.f : .01f); })));
    }
    return l;
}
EngelbertProcessor::EngelbertProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "ENGELBERT", layout())
{
    pedals::table(); for (int p = 0; p < NPARAM; p++) { params[p] = apvts.getParameter(DEF[p].id); raw[p] = apvts.getRawParameterValue(DEF[p].id); }
    if (const int k = juce::jlimit(0, 3, winsize::kept("sag", (int)DEF[SAG].def)); k != (int)DEF[SAG].def) params[SAG]->setValueNotifyingHost((float)k / 3.f);      /* it belongs to the way one plays: a new window starts with the one last chosen */
}
bool EngelbertProcessor::isBusesLayoutSupported(const BusesLayout &l) const { auto o = l.getMainOutputChannelSet(); return o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo(); }
pedals::Set EngelbertProcessor::setting() const
{
    const int k = juce::jlimit(0, pedals::NKINDS - 1, whole(KIND)); if (k < pedals::OWN) return pedals::table().s[juce::jlimit(0, 11, whole(ROOT))][k];
    pedals::Set s; for (int i = 0; i < 7; i++) s[(size_t)i] = juce::jlimit(0, 2, whole(PED + i)) - 1; return s;
}
void EngelbertProcessor::prepareToPlay(double sr, int block)
{
    for (auto &k : key) k = Key(); for (auto &n : note) n = Note(); nDue = nFresh = 0; now = 0; lastPress = lastDue = -1e9; pedal = false; bendAll = wheel = 0; std::fill(std::begin(bend), std::end(bend), 0.f); std::fill(std::begin(pressure), std::end(pressure), 0.f);
    untilControls = 0; octNow = whole(OCT); mask = 0; voice = eb::Voicing(); set = eb::Settings(); controls(true); player.prepare(sr, voice, set); player.choose(whole(HARP)); choose(); for (int m = eb::LO; m <= eb::HI; m++) for (int h = 0; h < 2; h++) player.strings(h).tune(m, tuning.semis[m]);
    L.assign((size_t)juce::jmax(block, 512), 0.f); R = L; setLatencySamples(player.latency());
}
/* the hand that comes back to a string: at 100 it never does, the harp rings on by itself; at 0 it is there at once */
float EngelbertProcessor::loose() const { const float r = juce::jlimit(0.f, 1.f, 1 - value(RING)); return .45f * r * r * std::sqrt(r); }
/* every 32 samples, so nothing steps */
void EngelbertProcessor::controls(bool atOnce)
{
    auto g = [atOnce](float &a, float b) { a += (b - a) * (atOnce ? 1.f : .10f); };
    g(voice.finger, 2 * value(FINGER) - 1); g(voice.air, std::pow(2 * value(WOOD), 1.4f)); g(voice.halo, 2 * value(HALO)); g(voice.human, 2 * value(LIFE)); g(voice.dynamic, 2 * value(TOUCH)); g(voice.width, value(WIDTH) * 1.29f);
    const float room = value(ROOM), size = value(SIZE); g(set.level, .60f * juce::Decibels::decibelsToGain(value(VOL), -30.f)); g(set.stage, value(STAGE)); g(set.hall, 2.2f * room * room); set.hallTime = .70f * std::pow(15.f, size); set.warm = 2 * value(WARM) - 1; set.tape = tapeOf(value(TAPE));
    if (atOnce) return;
    player.voice(voice); player.set(set); const float hand = loose();
    for (int h = 0; h < 2; h++) { auto &s = player.strings(h); if (!s.alive()) continue; for (int m = eb::LO; m <= eb::HI; m++) { if (s.level(m) <= 0) continue; s.bend(m, bendOf(m)); if (note[m].free && s.handOn(m) < .99f) s.mute(m, note[m].hush ? juce::jmax(.35f, hand) : hand); } }
}
float EngelbertProcessor::bendOf(int m) const { const auto &n = note[m]; return bendAll + (n.ch > 1 ? bend[n.ch] : n.fixed); }
/* before the block's notes: the harp, the pedals. What sounds keeps sounding */
void EngelbertProcessor::choose()
{
    player.choose(whole(HARP)); octNow = whole(OCT); const unsigned m = value(SCALE) > .5f ? pedals::heard(setting()) : 0xFFFu; if (m != mask) { mask = m; for (int h = 0; h < 2; h++) player.strings(h).scale(m); }
}
void EngelbertProcessor::silence(bool atOnce)
{
    nDue = nFresh = 0; pedal = false; for (int k = 0; k < 128; k++) if (key[k].on || key[k].down) { key[k].down = false; lift(k); } for (auto &n : note) { n.holders = 0; n.free = true; n.hush = n.hush || atOnce; }
    if (atOnce) for (int h = 0; h < 2; h++) player.strings(h).muteAll(.35f);
}
void EngelbertProcessor::pluck(int m, int step, float v, int ch, bool free)
{
    auto &n = note[m]; n.free = free; n.hush = false; n.ch = ch; n.step = step; n.vel = v; n.top = 0; n.fixed = 0; auto &s = player.strings(); s.bend(m, bendOf(m)); s.pluck(m, v);
}
void EngelbertProcessor::letGo(int m) { auto &n = note[m]; if (--n.holders > 0) return; n.holders = 0; n.free = true; n.fixed = n.ch > 1 ? bend[n.ch] : n.fixed; n.ch = 0; }
/* SCALE: the key becomes a string here, once, when it goes down */
void EngelbertProcessor::press(int k, float v, int ch)
{
    if (tuning.skips(k)) return;
    if (key[k].on) lift(k);
    const auto s = pedals::map(k, value(SCALE) > .5f, value(WHITE) > .5f, setting()); if (!s.on) return;
    int m = s.note - 12 * octNow; while (m < eb::LO) m += 12; while (m > eb::HI) m -= 12;
    auto &q = key[k]; q.on = q.down = true; q.note = m; q.step = s.step; q.ch = ch; q.vel = v; q.press = 0; q.hurry = .6f + .4f * (float)dice(); note[m].holders++;
    /* SAG: hands do not fall on the strings like keys. A chord is rolled from below, a single note comes a little late */
    const int sag = whole(SAG); if (sag <= 0) { pluck(m, s.step, v, value(MPE) > .5f ? ch : 0, false); return; }
    const float ms[] = { 0, 9, 24, 48 }; const double st = ms[sag] * .001 * getSampleRate(); double at = now + st * .22 * (1 + dice());
    if (now - lastPress < .035 * getSampleRate()) at = juce::jmax(now, lastDue) + st * (1 + .42 * dice()); at = juce::jmin(at, now + 9 * st); lastPress = now; lastDue = at;
    if (nDue == 64) { pluck(m, s.step, v, 0, false); return; } const float soft = 1 + .035f * (float)sag * (float)dice(); due[nDue++] = { at, k, m, s.step, value(MPE) > .5f ? ch : 0, juce::jlimit(.02f, 1.f, v * soft), false };
}
void EngelbertProcessor::lift(int k) { auto &q = key[k]; if (!q.on) return; q.on = false; letGo(q.note); }
void EngelbertProcessor::land() { std::sort(fresh, fresh + nFresh, [](const Fresh &a, const Fresh &b) { return a.key < b.key; }); const int n = nFresh; nFresh = 0; for (int i = 0; i < n; i++) press(fresh[i].key, fresh[i].vel, fresh[i].ch); }
void EngelbertProcessor::handle(const juce::MidiMessage &m)
{
    const int ch = juce::jlimit(1, 16, m.getChannel()); const bool own = value(MPE) > .5f && ch > 1;
    if (m.isNoteOn()) { if (nFresh == 32) land(); fresh[nFresh++] = { m.getNoteNumber(), m.getFloatVelocity(), ch }; return; }
    land();
    if (m.isNoteOff()) { const int n = m.getNoteNumber(); key[n].down = false; if (!pedal) lift(n); }
    else if (m.isPitchWheel()) { const float x = (float)(m.getPitchWheelValue() - 8192) / 8192.f; if (own) bend[ch] = 48 * x; else bendAll = 2 * x; }
    else if (m.isChannelPressure()) { const float x = (float)m.getChannelPressureValue() / 127.f; if (own) pressure[ch] = x; else pressure[0] = x; }
    else if (m.isAftertouch()) key[m.getNoteNumber()].press = (float)m.getAfterTouchValue() / 127.f;
    else if (m.isAllSoundOff()) silence(true);
    else if (m.isAllNotesOff()) silence(false);
    else if (m.isController()) { const float x = (float)m.getControllerValue() / 127.f; switch (m.getControllerNumber()) {
        case 1: wheel = x; break;
        case 64: pedal = x >= .5f; if (!pedal) for (int k = 0; k < 128; k++) if (key[k].on && !key[k].down) lift(k); break; default: break; } }
}
/* bisbigliando: the held strings are brushed again and again, very softly. The mod wheel asks for it, or pressure on a key */
void EngelbertProcessor::whisper(int n)
{
    for (int k = 0; k < 128; k++) { auto &q = key[k]; if (!q.on || !q.down) continue; const float how = juce::jmax(wheel, q.press, juce::jmax(pressure[0], value(MPE) > .5f && q.ch > 1 ? pressure[q.ch] : 0.f)); if (how < .06f) { q.hurry = juce::jmax(q.hurry, .5f); continue; }
        q.hurry -= (float)n / (float)getSampleRate() * (8.5f + 5 * how); if (q.hurry > 0) continue; q.hurry += 1 + .16f * (float)dice();
        auto &t = note[q.note]; if (t.free) continue; const float v = juce::jlimit(.03f, 1.f, (.14f + .50f * how) * (.45f + .55f * q.vel) * (1 + .22f * (float)dice())); t.vel = juce::jmax(t.vel * .8f, v); t.top = 0; player.strings().brush(q.note, v); }
}
void EngelbertProcessor::finger(int string, float vel) { int a, b, c, d; mouse.prepareToWrite(1, a, b, c, d); if (b == 1) { touches[a] = { string, vel }; mouse.finishedWrite(1); } }
void EngelbertProcessor::render(float *l, float *r, int n)
{
    while (n > 0) {
        if (untilControls <= 0) { controls(); whisper(32); untilControls = 32; }
        for (int i = 0; i < nDue; i++) if (due[i].at <= now) { const auto d = due[i]; const bool held = key[d.key].on && key[d.key].note == d.note; pluck(d.note, d.step, d.vel, d.ch, !held && note[d.note].holders <= 0); for (int j = i + 1; j < nDue; j++) due[j - 1] = due[j]; nDue--; i--; }
        const int k = juce::jmin(n, untilControls); player.render(l, r, k);
        for (int i = 0; i < k; i++) if (!std::isfinite(l[i]) || !std::isfinite(r[i])) { std::fill(l, l + k, 0.f); std::fill(r, r + k, 0.f); player.prepare(getSampleRate(), voice, set); mask = 0; choose(); break; }
        l += k; r += k; n -= k; untilControls -= k; now += k; }
}
void EngelbertProcessor::processBlock(juce::AudioBuffer<float> &buf, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); if (L.empty()) return; ++blocks;
    auto out = [&](int from, int to) { while (from < to) { const int c = juce::jmin(to - from, (int)L.size()); render(L.data(), R.data(), c);
        if (buf.getNumChannels() >= 2) { buf.copyFrom(0, from, L.data(), c); buf.copyFrom(1, from, R.data(), c); } else if (buf.getNumChannels() == 1) for (int i = 0; i < c; i++) buf.setSample(0, from + i, .5f * (L[(size_t)i] + R[(size_t)i]));
        from += c; } };
    if (tuning.update()) for (int m = eb::LO; m <= eb::HI; m++) for (int h = 0; h < 2; h++) player.strings(h).tune(m, tuning.semis[m]);
    choose(); int pos = 0;
    { int a, b, c, d; mouse.prepareToRead(mouse.getNumReady(), a, b, c, d); for (int i = 0; i < b + d; i++) { const auto t = touches[i < b ? a + i : c + i - b]; const int step = 45 - t.string; int m = (value(SCALE) > .5f ? pedals::noteOf(setting(), step) : pedals::noteOf({}, step)) - 12 * octNow; while (m < eb::LO) m += 12; pluck(m, step, t.vel, 0, note[m].holders <= 0); } mouse.finishedRead(b + d); }
    for (const auto meta : midi) { const int at = juce::jlimit(0, n, meta.samplePosition); if (at > pos) { land(); out(pos, at); pos = at; } if (meta.numBytes > 3) continue; /* (SysEx: nothing here, and copying it would need memory) */ const auto m = meta.getMessage(); if (!midiLearn.handle(m, *this, value(MPE) > .5f && m.getChannel() > 1)) handle(m); }
    land(); if (pos < n) out(pos, n);
    for (int ch = 2; ch < buf.getNumChannels(); ch++) buf.clear(ch, 0, n);
    /* what the picture shows */
    float s[DRAWN] {}; for (int h = 0; h < 2; h++) { auto &q = player.strings(h); if (!q.alive()) continue; for (int m = eb::LO; m <= eb::HI; m++) { const float l = q.level(m); if (l <= 0) continue; auto &t = note[m]; float v = t.vel; if (l < 1) { t.top = juce::jmax(t.top, l); v *= std::pow(juce::jmin(1.f, l / t.top), .7f); } auto &to = s[drawn(t.step)]; to = juce::jmax(to, juce::jmin(1.f, .25f + .9f * v) * juce::jmin(1.f, v * 12)); } }
    for (int i = 0; i < DRAWN; i++) shown[i] = s[i];
}
void EngelbertProcessor::setCurrentProgram(int i)
{
    if (i < 0 || i >= getNumPrograms()) return;
    program = i; setUserName({}); float v[NPARAM]; bool named[NPARAM] {}; for (int p = 0; p < NPARAM; p++) v[p] = DEF[p].def; for (auto &s : presets()[(size_t)i].set) { v[s.p] = s.v; named[s.p] = true; }
    for (int p = 0; p < NPARAM; p++) if (ofTheSound(p) || named[p]) params[p]->setValueNotifyingHost(params[p]->convertTo0to1(v[p]));
}
void EngelbertProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto st = apvts.copyState(); st.setProperty("uiScale", uiScale, nullptr); st.setProperty("program", program.load(), nullptr); st.setProperty("user", userName(), nullptr); midiLearn.save(st, *this);
    if (auto x = st.createXml()) copyXmlToBinary(*x, dest);
}
void EngelbertProcessor::setStateInformation(const void *data, int size)
{
    if (auto x = getXmlFromBinary(data, size)) if (x->hasTagName(apvts.state.getType())) { auto t = juce::ValueTree::fromXml(*x); uiScale = (double)t.getProperty("uiScale", 0.0); program = juce::jlimit(0, getNumPrograms() - 1, (int)t.getProperty("program", 0)); setUserName(t.getProperty("user", "").toString()); midiLearn.load(t, *this);
        apvts.replaceState(t); }
}
juce::AudioProcessorEditor *EngelbertProcessor::createEditor() { return new EngelbertEditor(*this); }
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new EngelbertProcessor(); }
