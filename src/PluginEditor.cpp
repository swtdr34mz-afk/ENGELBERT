/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (ENGELBERT) */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "WindowSize.h"
#include "UserPresets.h"
#include "TipsText.h"
#include "ManualText.h"
#include "Keys.h"
using namespace eb_ui; using namespace ebp; using juce::Colour;

/* the layout is that of tools/design/compose.py */
namespace {
const Colour GLOW(0xffffb454), HOT(0xfffff2d6), GOLD(0xffe8c27a), PALE(0xffa3835a), NIGHT(0xff0b0907);      /* one light for everything that shines: the warm one of a halo; what is written is leaf gold */
constexpr int KNOB[12] = { FINGER, WARM, WOOD, RING, HALO, LIFE, TOUCH, WIDTH, STAGE, ROOM, SIZE, VOL };
const juce::Rectangle<int> DISPLAY(1140, 27, 322, 40), PREV(1140, 27, 42, 40), NEXT(1360, 27, 36, 40), SAVE(1396, 27, 66, 40), NAME(1182, 27, 178, 40);
constexpr float TABLET_X = 1374, TITLE_Y = 449, ROW1 = 487, ROW2 = 516;
inline float sm(float a, float b, float x) { x = juce::jlimit(0.0f, 1.0f, (x - a) / (b - a)); return x * x * (3 - 2 * x); }
/* a picture made for the screen's pixels, put exactly on them (while the window is being resized it only stretches) */
void exact(juce::Graphics &g, const juce::Image &im, juce::Point<float> at, float size, float opacity)
{
    const float s = g.getInternalContext().getPhysicalPixelScaleFactor(); g.setOpacity(opacity);
    if (std::abs((float)im.getWidth() - size * s) < 1.0f) g.drawImageTransformed(im, juce::AffineTransform::scale(1.0f / s).translated(at));
    else g.drawImageTransformed(im, juce::AffineTransform::scale(size / (float)im.getWidth()).translated(at));
}
inline void tap(const pics::Rgb &im, float x, float y, float *o) { x = juce::jlimit(0.0f, (float)im.w - 1.01f, x); y = juce::jlimit(0.0f, (float)im.h - 1.01f, y); const int i = (int)x, j = (int)y; const float p = x - (float)i, q = y - (float)j; const uint8_t *a = &im.p[(size_t)((j * im.w + i) * 3)], *c = a + im.w * 3; for (int z = 0; z < 3; z++) o[z] = ((float)a[z] * (1 - p) + (float)a[z + 3] * p) * (1 - q) + ((float)c[z] * (1 - p) + (float)c[z + 3] * p) * q; }
/* cuts one light out of the lit picture: `weight` says where it is its own (panel units) */
template <class F> juce::Image cut(const pics::Rgb &a, const pics::Rgb &b, float s, juce::Rectangle<float> r, juce::Rectangle<float> &box, F weight)
{
    const auto q = r.transformedBy(juce::AffineTransform::scale(s)).getSmallestIntegerContainer().getIntersection({ 0, 0, a.w, a.h }); auto im = pics::blank(juce::jmax(1, q.getWidth()), juce::jmax(1, q.getHeight())); box = q.toFloat() / s; const juce::Image::BitmapData o(im, juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < q.getHeight(); y++) for (int x = 0; x < q.getWidth(); x++) {
        const size_t i = (size_t)(((y + q.getY()) * a.w + x + q.getX()) * 3); const uint8_t *A = &a.p[i], *B = &b.p[i]; const int most = juce::jmax(B[0] - A[0], B[1] - A[1], B[2] - A[2]); if (most < 2) continue;
        const float on = sm(1, 20, (float)most) * weight(((float)(x + q.getX()) + .5f) / s, ((float)(y + q.getY()) + .5f) / s); const int A8 = juce::jlimit(0, 255, juce::roundToInt(255 * on)); if (A8 < 1) continue;
        ((juce::PixelARGB *)o.getPixelPointer(x, y))->setARGB((uint8_t)A8, (uint8_t)juce::jmin(A8, (int)((float)B[0] * on)), (uint8_t)juce::jmin(A8, (int)((float)B[1] * on)), (uint8_t)juce::jmin(A8, (int)((float)B[2] * on))); }
    return im;
}
/* smooth noise for the grain of the caps */
inline float hash(int x, int y) { uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return (float)((h ^ (h >> 16)) & 0xffff) / 32767.5f - 1; }
inline float noise(float x, float y) { const float fx = std::floor(x), fy = std::floor(y), p = x - fx, q = y - fy, u = p * p * (3 - 2 * p), v = q * q * (3 - 2 * q); const int i = (int)fx, j = (int)fy; return (hash(i, j) * (1 - u) + hash(i + 1, j) * u) * (1 - v) + (hash(i, j + 1) * (1 - u) + hash(i + 1, j + 1) * u) * v; }
}
void Lamp::draw(juce::Graphics &g, float l) const { if (l >= .004f && light.isValid()) exact(g, light, box.getPosition(), box.getWidth(), juce::jmin(1.0f, l)); }
bool Lamp::towards(float to, float dt, float up, float down)
{
    v += (to - v) * juce::jmin(1.0f, dt * (to > v ? up : down)); if (std::abs(v - to) < 0.004f) v = to;
    if (std::abs(v - shown) > 0.008f || (v == to && shown != to)) { shown = v; return true; } return false;
}

/* ---- the knobs */
Control::Control(Panel &p, int i, int pr) : index(i), param(pr), panel(p) { setMouseCursor(juce::MouseCursor::UpDownResizeCursor); setTitle(DEF[pr].name); }
bool Control::hitTest(int x, int y) { return juce::Point<float>((float)x, (float)y).getDistanceFrom({ SIDE * .5f, SIDE * .5f }) < HIT; }
/* The cap stands still in its light, as rendered. What turns with it is what belongs to the stone: its clouds, a vein, fine scratches, and the pointer, gold laid into a groove. */
void Control::make(float v)
{
    const auto &S = panel.dark, &B = panel.lit; const int n = juce::roundToInt(SIDE * panel.px); if (n < 4 || S.w < 4 || B.w < 4) return;
    constexpr float TOP = 21.0f, FROM = 4.8f, TO = 19.0f, HALF = 2.1f;      /* the flat top of the cap; the pointer */
    const float X0 = KNOB_X[index], Y0 = KNOB_Y[index], AX = 750 + (X0 - 750) * 1.0132f - X0, AY = 480 + (Y0 - 480) * 1.0132f - Y0;      /* the cap stands up towards the eye, so its top lies a little further out than its foot */
    const float half = SIDE * .5f, u = (float)SIDE / (float)n, sx = (float)S.w / 1500, sy = (float)S.h / 960, turn = juce::degreesToRadians(v * 270.0f - 135.0f), cs = std::cos(turn), sn = std::sin(turn), any = sm(0, .02f, v);
    if (madeFor != panel.px || plainN != n) {      /* the top without its own marks: only its light */
        plainN = n; plain.assign((size_t)(n * n * 4), 0.f); std::vector<float> t(plain.size(), 0.f); const float sg = 3.2f / u; const int R = (int)(2.6f * sg); std::vector<float> k((size_t)(2 * R + 1)); for (int i = -R; i <= R; i++) k[(size_t)(i + R)] = std::exp(-.5f * (float)(i * i) / (sg * sg)); std::vector<float> a(plain.size(), 0.f);
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { const float dx = ((float)x + .5f) * u - half, dy = ((float)y + .5f) * u - half; if (std::hypot(dx - AX, dy - AY) > TOP) continue; float q[3]; tap(S, (X0 + dx) * sx - .5f, (Y0 + dy) * sy - .5f, q); float *o = &a[(size_t)((y * n + x) * 4)]; for (int z = 0; z < 3; z++) o[z] = q[z]; o[3] = 1; }
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) for (int i = juce::jmax(-R, -x); i <= juce::jmin(R, n - 1 - x); i++) for (int z = 0; z < 4; z++) t[(size_t)((y * n + x) * 4 + z)] += k[(size_t)(i + R)] * a[(size_t)((y * n + x + i) * 4 + z)];
        for (int y = 0; y < n; y++) for (int i = juce::jmax(-R, -y); i <= juce::jmin(R, n - 1 - y); i++) for (int x = 0; x < n * 4; x++) plain[(size_t)(y * n * 4 + x)] += k[(size_t)(i + R)] * t[(size_t)((y + i) * n * 4 + x)]; }
    drawn = v; madeFor = panel.px;
    struct Hair { float x, y, c, s, l, a; } hair[7]; juce::Random r(param * 7919 + 13); for (auto &h : hair) { const float q = TOP * .92f * std::sqrt(r.nextFloat()), a = r.nextFloat() * 6.28f, w = r.nextFloat() * 6.28f; h = { q * std::cos(a), q * std::sin(a), std::cos(w), std::sin(w), 3 + 7 * r.nextFloat(), .4f + .6f * r.nextFloat() }; }
    const float s1 = r.nextFloat() * 90, s2 = r.nextFloat() * 90, film = .4f + .6f * r.nextFloat(), lean = r.nextFloat() * 6.28f, lc = std::cos(lean), ls = std::sin(lean), off = 5 * (r.nextFloat() - .5f), deep = .4f + .6f * r.nextFloat(); auto b = pics::blank(n, n);
    {
        const juce::Image::BitmapData bd(b, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
            const float dx = ((float)x + .5f) * u - half, dy = ((float)y + .5f) * u - half, d = std::sqrt(dx * dx + dy * dy); if (d > half) continue;
            float k[3], q0[3], l[3]; const float X = (X0 + dx) * sx - .5f, Y = (Y0 + dy) * sy - .5f; tap(S, X, Y, q0); tap(B, X, Y, l); for (int z = 0; z < 3; z++) k[z] = q0[z];
            const float cx = dx - AX, cy = dy - AY, cd = std::sqrt(cx * cx + cy * cy); float mark = 0;
            if (cd < TOP) {
                const float qx = cx * cs + cy * sn, qy = cy * cs - cx * sn, on = 1 - sm(TOP - 5, TOP - 1, cd); const float *P = &plain[(size_t)((y * n + x) * 4)];
                float m = 1 + .045f * noise(qx * .16f + s1, qy * .16f + s2) + .030f * noise(qx * .55f + s2, qy * .55f + s1), worn = 0;
                { const float e = qx * lc + qy * ls + off + 2.6f * noise(qx * .13f + s2, qy * .13f + s1), w = .35f + .5f * juce::jmax(0.f, noise(qx * .3f + s1, s2)); m *= 1 - .20f * deep * std::exp(-e * e / (w * w)) * juce::jlimit(0.f, 1.f, .6f + 1.2f * noise(qy * .17f + s2, qx * .17f)); }
                for (auto &h : hair) { const float zx = qx - h.x, zy = qy - h.y, w = zx * h.c + zy * h.s, e = zy * h.c - zx * h.s; if (w > 0 && w < h.l) worn += 9 * h.a * std::exp(-e * e * 11) * (1 - w / h.l); }
                const float grease = noise(qx * .10f + s2, qy * .10f + s1); worn += 4 * film * grease * grease; if (P[3] > 1e-4f) for (int z = 0; z < 3; z++) k[z] += (P[z] / P[3] * m + worn - k[z]) * on;
                const float mid = (TO + FROM) * .5f, len = (TO - FROM) * .5f, along = juce::jmax(0.0f, std::abs(-qy - mid) - (len - HALF)), sd = std::sqrt(qx * qx + along * along) - HALF; mark = 1 - sm(-.35f, .45f, sd);
                /* the groove: its upper left wall lies in shade, the lower right one catches the lamp; gold leaf inside */
                const float nx = (qx * cs - along * (-qy > mid ? -1.f : 1.f) * sn), ny = (qx * sn + along * (-qy > mid ? -1.f : 1.f) * cs), side = (nx * .6f + ny * .8f) / HALF, rim = (1 - sm(.2f, 1.3f, sd)) * (1 - mark); for (int z = 0; z < 3; z++) k[z] *= 1 - .34f * rim * (side < 0 ? 1.f : .35f); const float g = .80f + .34f * side + .10f * noise(qx * 1.3f + s1, qy * .5f), gold[3] = { 226, 156, 56 };
                for (int z = 0; z < 3; z++) k[z] += (juce::jlimit(20.f, 255.f, gold[z] * g) - k[z]) * mark; }
            /* the ring: from the lower left round to the value, a clean end in the ring itself, soft where its light only falls on the stone */
            const float at = (std::atan2(dx, -dy) * 57.29578f + 135) / 270, away = std::abs(d - RING), soft = (.7f + 15 * sm(3, 20, away)) / (RING * 4.712f), on = any * sm(-soft, soft, v - at) * sm(-.06f, -.012f, at) * (1 - sm(half - 7, half - 1, d)) * (1 - .8f * mark);
            float most = 0; for (int z = 0; z < 3; z++) { const float e = juce::jmax(0.0f, l[z] - q0[z]) * on; most = juce::jmax(most, e); k[z] += e; }
            const float A = juce::jmax(1 - sm(TOP, TOP + 2, cd), juce::jmin(1.0f, most / 14)); if (A < .004f) continue; const int a8 = juce::roundToInt(255 * A); int o[3]; for (int z = 0; z < 3; z++) o[z] = juce::jlimit(0, a8, juce::roundToInt(k[z] * A)); ((juce::PixelARGB *)bd.getPixelPointer(x, y))->setARGB((uint8_t)a8, (uint8_t)o[0], (uint8_t)o[1], (uint8_t)o[2]); }
    }
    body = pics::finished(b);
}
void Control::paint(juce::Graphics &g)
{
    auto *pr = panel.proc.param(param); const float n = pr->getValue(); if (std::abs(n - drawn) > 1e-5f || madeFor != panel.px) make(n);
    if (body.isValid()) exact(g, body, {}, (float)SIDE, 1);
    if (panel.proc.midiLearn.isLearning(pr->getParameterIndex())) { g.setColour(HOT); g.drawEllipse(getLocalBounds().toFloat().withSizeKeepingCentre(HIT * 2, HIT * 2), 2.5f); }
}
void Control::mouseEnter(const juce::MouseEvent &) { panel.show(param); }
void Control::mouseExit(const juce::MouseEvent &) { if (!open) panel.show(-1); }
void Control::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param);
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    if (e.mods.isCommandDown()) return;      /* (typing a value: swtd::ValueEntry) */
    start = p->getValue(); open = true; grip.take(p); panel.show(param);
}
void Control::mouseDrag(const juce::MouseEvent &e)
{
    if (!open) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, start - (float)e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1100.0f : 240.0f));
    if (std::abs(v - p->getValue()) > 1e-6f) p->setValueNotifyingHost(v);
}
void Control::mouseUp(const juce::MouseEvent &) { if (!open) return; open = false; grip.letGo(); if (!isMouseOver()) panel.show(-1); }
void Control::mouseDoubleClick(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    auto *p = panel.proc.param(param); swtd::gestureTouch(this, p); p->setValueNotifyingHost(p->getDefaultValue()); start = p->getValue();
}
void Control::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    const int s = swtd::wheelSteps(this, w); if (s == 0) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, p->getValue() + (float)s * 0.02f); if (std::abs(v - p->getValue()) < 1e-6f) return;
    swtd::gestureTouch(this, p); p->setValueNotifyingHost(v);
}

Bead::Bead(Panel &p, int i, int pr, int w) : index(i), param(pr), panel(p) { setBounds((int)BEAD_X[i] - 22, (int)HEAD_Y - 20, w, 40); setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(DEF[pr].name); }
void Bead::step(float dt) { if (lamp.towards(on() ? 1.0f : 0.0f, dt, 16, 12)) repaint(); }
bool Bead::on() const { return panel.proc.value(param) > .5f && (param != WHITE || panel.proc.value(SCALE) > .5f); }      /* (white keys need a scale: without one that lamp stays dark) */
void Bead::paint(juce::Graphics &g)
{
    { juce::Graphics::ScopedSaveState k(g); g.addTransform(juce::AffineTransform::translation((float)-getX(), (float)-getY())); lamp.draw(g, lamp.shown); }
    if (isMouseOver()) { const auto c = juce::Point<float>(BEAD_X[index] - (float)getX(), HEAD_Y - (float)getY()); g.setColour(GOLD.withAlpha(.60f)); g.drawEllipse(c.x - 12, c.y - 12, 24, 24, 1.2f); }
    if (panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex())) { g.setColour(HOT); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(2), 6, 2); }
}
void Bead::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param); if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    const float to = on() ? 0.0f : 1.0f; if (param == WHITE && to > 0 && panel.proc.value(SCALE) < .5f) panel.choose(SCALE, 1);
    if (std::abs(p->getValue() - to) > 1e-6f) { swtd::gestureTouch(this, p); p->setValueNotifyingHost(to); } panel.say(juce::String(DEF[param].name) + "   " + shownAs(param, panel.proc.value(param)));
}

/* ---- the tablet's words */
Word::Word(Panel &p, int i, int pr, int v) : index(i), param(pr), value(v), panel(p) { setBounds(juce::Rectangle<float>(WORD_W[i] + 22, 23).withCentre({ WORD_X[i], WORD_Y[i] }).toNearestInt()); setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(juce::String(DEF[pr].name) + " " + shownAs(pr, (float)v)); }
bool Word::on() const { return panel.proc.whole(param) == value; }
void Word::step(float dt) { if (lamp.towards(on() ? 1.0f : 0.0f, dt, 16, 9)) if (auto *q = getParentComponent()) q->repaint(lamp.box.getSmallestIntegerContainer().expanded(1)); }
void Word::paint(juce::Graphics &g)
{
    if (isMouseOver() && !on()) { g.setColour(GLOW.withAlpha(.70f)); g.fillRoundedRectangle(getLocalBounds().toFloat().withSizeKeepingCentre((float)getWidth() - 24, 1.4f).translated(0, 9.4f), .7f); }
    if (panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex())) { g.setColour(HOT); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(2), 5, 1.6f); }
}
void Word::mouseDown(const juce::MouseEvent &e) { if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, panel.proc.param(param)); return; } panel.choose(param, value); if (param == SAG) winsize::keep("sag", value); }

/* ---- the pedals: D C B for the left foot, E F G A for the right one, as they stand at a real harp */
juce::Point<float> Pedals::place(int l) { static const int row[7] = { 0, 0, 1, 1, 1, 1, 0 }, col[7] = { 1, 0, 0, 1, 2, 3, 2 }; const int n = row[l] ? 4 : 3; return { TABLET_X + ((float)col[l] - (float)(n - 1) * .5f) * 46, row[l] ? ROW2 : ROW1 }; }
int Pedals::who(juce::Point<int> p) const
{
    const auto q = p.toFloat() + getPosition().toFloat(); if (std::abs(q.y - TITLE_Y) < 16 && std::abs(q.x - TABLET_X) < 92) return q.x < split ? KEY : NAME;
    for (int i = 0; i < 7; i++) { const auto c = place(i); if (std::abs(q.x - c.x) < 23 && std::abs(q.y - c.y) < 14.5f) return i; } return NOBODY;
}
void Pedals::step() { auto &p = panel.proc; const auto s = p.setting(); int now = p.whole(KIND) + 16 * p.whole(ROOT) + (p.value(SCALE) > .5f ? 4096 : 0); for (int a : s) now = now * 3 + a + 1; if (now != seen) { seen = now; repaint(); } }
void Pedals::paint(juce::Graphics &g)
{
    g.addTransform(juce::AffineTransform::translation((float)-getX(), (float)-getY())); auto &p = panel.proc; const bool on = p.value(SCALE) > .5f; const auto s = p.setting(); const int kind = p.whole(KIND), root = p.whole(ROOT);
    if (!on) { panel.hotText(g, "ALL TWELVE", { TABLET_X, TITLE_Y }, 20, .08f, .9f, 176); split = 0; }
    else if (kind == pedals::OWN) { panel.hotText(g, "MY PEDALS", { TABLET_X, TITLE_Y }, 20, .08f, 1, 176); split = 0; }
    else {
        int l = 0, best = 9; for (int i = 0; i < 7; i++) if (pedals::pc(i, s[(size_t)i]) == root) if (const int c = s[(size_t)i] == 0 ? 0 : s[(size_t)i] < 0 ? 1 : 2; c < best) { best = c; l = i; }      /* the root as this scale writes it */
        const juce::String a(juce::String::charToString((juce::juce_wchar)pedals::LETTER[l])), b(pedals::NAME[kind]); const int acc = s[(size_t)l]; float h = 20; auto w1 = panel.wide(a, h, .08f), w2 = panel.wide(b, h, .08f); float gap = acc ? 23.f : 11.f, all = w1 + gap + w2; if (all > 178) { h *= 178 / all; w1 *= 178 / all; w2 *= 178 / all; gap *= 178 / all; all = 178; }
        const float x = TABLET_X - all * .5f; panel.hotText(g, a, { x + w1 * .5f, TITLE_Y }, h, .08f, 1); if (acc) panel.sign(g, { x + w1 + gap * .40f, TITLE_Y }, acc, h * .055f, true); panel.hotText(g, b, { x + w1 + gap + w2 * .5f, TITLE_Y }, h, .08f, 1); split = x + w1 + gap * .8f; }
    for (int i = 0; i < 7; i++) { const auto c = place(i); g.setColour((on ? GOLD : PALE.interpolatedWith(GOLD, .55f)).withMultipliedAlpha(hover == i ? 1.f : .92f).brighter(hover == i ? .35f : 0.f)); panel.write(g, juce::String::charToString((juce::juce_wchar)pedals::LETTER[i]), c.translated(-9, 0), 17, 0); if (on) panel.sign(g, c.translated(9, 0), s[(size_t)i], .92f, s[(size_t)i] != 0); }
}
void Pedals::push(int l, int by)
{
    auto &p = panel.proc; auto s = p.setting(); auto put = [&](int q, int v) { auto *r = p.param(q); const float to = r->convertTo0to1((float)v); if (std::abs(to - r->getValue()) > 1e-6f) { swtd::gestureTouch(this, r); r->setValueNotifyingHost(to); } };
    if (p.value(SCALE) < .5f) put(SCALE, 1); auto &a = s[(size_t)l]; a = by == 0 ? (a + 2) % 3 - 1 : juce::jlimit(-1, 1, a + by); for (int i = 0; i < 7; i++) put(PED + i, s[(size_t)i] + 1); put(KIND, pedals::OWN); panel.say(juce::String(DEF[PED + l].name) + "   " + shownAs(PED + l, (float)(a + 1)));
}
void Pedals::menu(bool roots)
{
    juce::PopupMenu m; auto &p = panel.proc; if (roots) for (int i = 0; i < 12; i++) m.addItem(1 + i, noteName(i), true, i == p.whole(ROOT)); else for (int i = 0; i < pedals::NKINDS; i++) { if (i == pedals::OWN) m.addSeparator(); m.addItem(1 + i, pedals::LONG[i], true, i == p.whole(KIND)); }
    juce::Component::SafePointer<Pedals> me(this); m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(juce::Rectangle<int>(184, 32).withCentre({ (int)TABLET_X - getX(), (int)TITLE_Y - getY() }))), [me, roots](int r) { if (me == nullptr || r <= 0) return; me->panel.choose(roots ? ROOT : KIND, r - 1); if (me->panel.proc.value(SCALE) < .5f) me->panel.choose(SCALE, 1); });
}
void Pedals::mouseMove(const juce::MouseEvent &e) { const int h = who(e.getPosition()); if (h == hover) return; hover = h; repaint(); if (h == NAME || h == KEY) panel.say(h == KEY ? juce::String("ROOT   ") + noteName(panel.proc.whole(ROOT)) : juce::String("SCALE"), 900); else if (h >= 0) panel.say(juce::String(DEF[PED + h].name) + "   " + shownAs(PED + h, (float)(panel.proc.setting()[(size_t)h] + 1)), 900); }
void Pedals::mouseDown(const juce::MouseEvent &e)
{
    const int h = who(e.getPosition()); if (h == NOBODY) return; const bool own = panel.proc.whole(KIND) == pedals::OWN || panel.proc.value(SCALE) < .5f;
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, panel.proc.param(h == KEY ? ROOT : h == NAME ? KIND : PED + h)); return; }
    if (h == NAME || h == KEY) menu(h == KEY && !own); else push(h, 0);
}
void Pedals::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &w)
{
    const int h = who(e.getPosition()); if (h == NOBODY) return; const int s = swtd::wheelSteps(this, w); if (s == 0) return;
    if (h < 7) { push(h, s > 0 ? 1 : -1); return; } if (panel.proc.value(SCALE) < .5f) { panel.choose(SCALE, 1); return; }      /* (the first notch brings the scale back, the next ones turn it) */
    const int pr = h == KEY ? ROOT : KIND, n = pr == KIND ? pedals::NKINDS : 12; panel.choose(pr, ((panel.proc.whole(pr) + (s > 0 ? 1 : -1)) % n + n) % n);
}

/* ---- the strings that sound: a spindle of light, widest in the middle, behind her near hand; three widths, one goes over into the next */
int Strings::at(juce::Point<float> p)
{
    int best = -1; float far = 11; for (int i = 0; i < DRAWN; i++) if (const float d = std::abs(p.x - STRING_X[i]); d < far) { far = d; best = i; } if (best < 0) return -1;
    return p.y > STRING_TOP[best] + 2 && p.y < STRING_END[best] - 2 ? best : -1;
}
void Strings::fit()
{
    const float s = (float)panel.dark.w / 1500.0f; const auto hand = pics::unpack(pics::load("hand_png")); constexpr float HALF = 20, AMP[WIDE] = { .30f, .62f, 1.0f };
    pics::each(DRAWN * WIDE, [&](int job) {
        const int i = job / WIDE, w = job % WIDE; auto &t = strip[i][w]; const float X = STRING_X[i], T = STRING_TOP[i], E = STRING_END[i]; const auto q = juce::Rectangle<float>(X - HALF, T, 2 * HALF, E - T).transformedBy(juce::AffineTransform::scale(s)).getSmallestIntegerContainer().getIntersection({ 0, 0, panel.dark.w, panel.dark.h }); t.box = q.toFloat() / s; auto im = pics::blank(q.getWidth(), q.getHeight());
        { const juce::Image::BitmapData o(im, juce::Image::BitmapData::writeOnly); const float fine = .35f / s;
        for (int y = 0; y < q.getHeight(); y++) { const float py = ((float)(q.getY() + y) + .5f) / s, u = juce::jlimit(0.f, 1.f, (py - T) / (E - T)), bow = std::sin(3.14159f * u), a = (2.0f + 2.6f * (float)i / 17) * AMP[w] * bow, along = juce::jlimit(.12f, 1.f, bow * 1.35f), thin = .55f + .45f / (.5f + a);
            for (int x = 0; x < q.getWidth(); x++) { const float px = ((float)(q.getX() + x) + .5f) / s, d = std::abs(px - X); float keep = 1; if (px >= HAND_X && py >= HAND_Y && px < HAND_X + HAND_W - 1 && py < HAND_Y + HAND_H - 1) { float h[3]; tap(hand, (px - HAND_X) * (float)hand.w / HAND_W - .5f, (py - HAND_Y) * (float)hand.h / HAND_H - .5f, h); keep = 1 - h[0] / 255; }
                const float e = .75f + fine, core = juce::jmin(1.f, (std::exp(-(d - a) * (d - a) / (e * e)) * .85f + std::exp(-d * d / 1.4f) * .60f + (1 - sm(a - .6f, a + .6f, d)) * .26f) * along * thin * 1.25f), out = juce::jmax(0.f, d - a), glow = (.50f * std::exp(-out / 2.8f) + .24f * std::exp(-out / 6.8f)) * along * (1 - sm(HALF - 7, HALF - 1, d)), A = (1 - (1 - core) * (1 - glow)) * keep; if (A < .004f) continue; const float c = core / (core + glow * (1 - core) + 1e-5f);
                const float r = 255, g = 176 + 66 * c, b = 88 + 116 * c; const int a8 = juce::roundToInt(255 * A); ((juce::PixelARGB *)o.getPixelPointer(x, y))->setARGB((uint8_t)a8, (uint8_t)juce::jmin(a8, (int)(r * A)), (uint8_t)juce::jmin(a8, (int)(g * A)), (uint8_t)juce::jmin(a8, (int)(b * A))); } } }
        t.im = im; });
    for (auto &a : strip) for (auto &t : a) t.im = pics::finished(t.im);
}
void Strings::step(float dt)
{
    const bool alive = panel.quiet < .6f; phase += dt; if (phase > 1000) phase -= 1000;
    for (int i = 0; i < DRAWN; i++) { const float to = alive ? panel.proc.swing(i) : 0.f; v[i] += (to - v[i]) * juce::jmin(1.f, dt * (to > v[i] ? 45.f : 12.f)); if (v[i] < .006f && to <= 0) v[i] = 0; const float show = v[i] * (1 + .05f * std::sin(phase * (17.f + 1.7f * (float)i) + (float)i)); if (std::abs(show - shown[i]) > .012f || (v[i] == 0 && shown[i] != 0)) { shown[i] = v[i] == 0 ? 0 : show; repaint((strip[i][0].box.getSmallestIntegerContainer() - getPosition()).expanded(1)); } }
}
void Strings::paint(juce::Graphics &g)
{
    g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality); g.addTransform(juce::AffineTransform::translation((float)-getX(), (float)-getY())); const auto clip = g.getClipBounds().toFloat();
    for (int i = 0; i < DRAWN; i++) { const float q = shown[i]; if (q < .01f || !clip.intersects(strip[i][0].box)) continue; const float at = juce::jlimit(0.f, (float)WIDE - 1.001f, q * WIDE - .9f), o = juce::jmin(1.f, .18f + 1.05f * std::sqrt(q)) * juce::jmin(1.f, q * 14); const int a = (int)at; const float f = at - (float)a; for (int k = 0; k < 2; k++) if (const auto &t = strip[i][a + k]; t.im.isValid()) exact(g, t.im, t.box.getPosition(), t.box.getWidth(), o * (k ? f : 1 - f)); }
}
void Strings::mouseDown(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return; const auto p = e.position + getPosition().toFloat(); lastX = p.x; lastT = juce::Time::getMillisecondCounter(); const int i = at(p); if (i >= 0) { const float u = (p.y - STRING_TOP[i]) / (STRING_END[i] - STRING_TOP[i]); panel.proc.finger(i, .45f + .35f * std::sin(3.14159f * juce::jlimit(0.f, 1.f, u))); }
}
/* strumming: every string the finger crosses, the faster the firmer */
void Strings::mouseDrag(const juce::MouseEvent &e)
{
    const auto p = e.position + getPosition().toFloat(); const auto t = juce::Time::getMillisecondCounter(); const float dx = p.x - lastX, ms = (float)juce::jmax<juce::int64>(1, (juce::int64)t - lastT), firm = juce::jlimit(.22f, .92f, .24f + .55f * std::abs(dx) / ms); if (std::abs(dx) < .5f) return;
    for (int k = 0; k < DRAWN; k++) { const int i = dx > 0 ? k : DRAWN - 1 - k; const float x = STRING_X[i]; if ((dx > 0 ? x > lastX && x <= p.x : x < lastX && x >= p.x) && p.y > STRING_TOP[i] - 8 && p.y < STRING_END[i] + 8) panel.proc.finger(i, firm); } lastX = p.x; lastT = t;
}

Panel::Panel(EngelbertProcessor &p) : proc(p), strings(*this), pedals(*this)
{
    setSize(W, H); setOpaque(true);
    { const auto m = pics::data("FrauncesLabel_ttf"); face = juce::Typeface::createSystemTypefaceFor(m.getData(), m.getSize()); }
    strings.setBounds(juce::Rectangle<int>::leftTopRightBottom((int)STRING_X[0] - 22, (int)STRING_TOP[16] - 12, (int)STRING_X[17] + 24, 840)); addAndMakeVisible(strings);
    auto bead = [&](int pr, int w) { addAndMakeVisible(beads.add(new Bead(*this, beads.size(), pr, w))); }; bead(SCALE, 104); bead(WHITE, 168); bead(MPE, 86);
    for (int i = 0; i < 12; i++) { auto *c = controls.add(new Control(*this, i, KNOB[i])); c->setBounds((int)KNOB_X[i] - Control::SIDE / 2, (int)KNOB_Y[i] - Control::SIDE / 2, Control::SIDE, Control::SIDE); addAndMakeVisible(c); }
    static const int of[13] = { HARP, HARP, OCT, OCT, OCT, SAG, SAG, SAG, SAG, TAPE, TAPE, TAPE, TAPE }, nr[13] = { 0, 1, 0, 1, 2, 0, 1, 2, 3, 0, 1, 2, 3 }; for (int i = 0; i < 13; i++) addAndMakeVisible(words.add(new Word(*this, i, of[i], nr[i])));
    pedals.setBounds(1276, 430, 196, 104); addAndMakeVisible(pedals);
    help.withZoom().withManual(kManual, "ENGELBERT"); help.setBounds(311, 33, 28, 28); addAndMakeVisible(help); kofi.setBounds(349, 33, 28, 28); addAndMakeVisible(kofi);
    entry.setBounds(NAME.reduced(2, 5)); entry.setFont(font(18)); entry.setJustification(juce::Justification::centred); entry.setInputRestrictions(24); entry.setSelectAllWhenFocused(true); entry.setTextToShowWhenEmpty("NAME", GLOW.withAlpha(0.4f));
    entry.setColour(juce::TextEditor::backgroundColourId, Colour(0xff120d08)); entry.setColour(juce::TextEditor::outlineColourId, GLOW.withAlpha(0.5f)); entry.setColour(juce::TextEditor::focusedOutlineColourId, GLOW); entry.setColour(juce::TextEditor::textColourId, HOT); entry.setColour(juce::TextEditor::highlightColourId, GLOW.withAlpha(0.35f)); entry.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    entry.onReturnKey = [this] { done(true); }; entry.onEscapeKey = [this] { done(false); }; addChildComponent(entry); entry.toFront(false);
    startTimerHz(60);
}
/* the board and the tablet: a click on a knob's name, or on one of the tablet's headings, brings them near */
std::vector<szoom::Section> Panel::sections()
{
    std::vector<szoom::Section> v; for (int i = 0; i < 12; i++) v.push_back({ { 12, 428, 380, 526 }, { KNOB_X[i] - 46, KNOB_Y[i] - 70, 92, 19 } }); for (float y : { 560.f, 627.f, 694.f, 785.f }) v.push_back({ { 1256, 402, 236, 478 }, { TABLET_X - 46, y - 10, 92, 20 } });
    return v;
}
void Panel::fit(double s)
{
    if (std::abs(s - px) < 1e-4) return;
    px = s; const int w = juce::jmax(1, juce::roundToInt(W * s)), h = juce::jmax(1, juce::roundToInt(H * s)); pics::each(2, [&](int i) { if (i == 0) dark = pics::sized("panel_jpg", w, h); else lit = pics::sized("lit_jpg", w, h); });
    const float k = (float)dark.w / 1500.0f; for (auto *b : beads) { const float x = BEAD_X[b->index]; b->lamp.light = pics::finished(cut(dark, lit, k, juce::Rectangle<float>(44, 40).withCentre({ x, HEAD_Y }), b->lamp.box, [=](float X, float Y) { return 1 - sm(9.5f, 18.5f, std::hypot(X - x, Y - HEAD_Y)); })); }
    /* the light of a word is its own as far as the middle between it and its neighbours */
    for (auto *q : words) { const int i = q->index; const float x = WORD_X[i], y = WORD_Y[i], hw = WORD_W[i] * .5f; float left = 13, right = 13, up = 13, down = 13; for (int j = 0; j < 13; j++) if (j != i) { const float dx = WORD_X[j] - x, dy = WORD_Y[j] - y; if (std::abs(dy) < 2) { const float gap = std::abs(dx) - hw - WORD_W[j] * .5f; (dx > 0 ? right : left) = juce::jmin(dx > 0 ? right : left, gap * .5f); } else if (std::abs(dy) < 30) (dy > 0 ? down : up) = juce::jmin(dy > 0 ? down : up, 11.5f); }
        q->lamp.light = pics::finished(cut(dark, lit, k, juce::Rectangle<float>::leftTopRightBottom(x - hw - left, y - up, x + hw + right, y + down), q->lamp.box, [=](float X, float Y) { const float ex = X < x ? (x - X - hw + 2) / left : (X - x - hw + 2) / right, ey = (std::abs(Y - y) - 5) / ((Y < y ? up : down) - 5), d = std::hypot(juce::jmax(0.f, ex), juce::jmax(0.f, ey)), z = 1 - sm(.12f, 1, d); return z; })); }
    strings.fit(); back = pics::finished(pics::image(dark)); for (auto *c : controls) c->drawn = -1; repaint();
}
void Panel::write(juce::Graphics &g, const juce::String &t, juce::Point<float> c, float h, float kern, float most) const
{
    auto f = font(h, kern); float w = juce::GlyphArrangement::getStringWidth(f, t) - kern * h; if (w > most) { f = f.withHeight(f.getHeight() * most / w); h *= most / w; w = most; }
    juce::GlyphArrangement a; a.addLineOfText(f, t, c.x - w * .5f, c.y + .3555f * h); a.draw(g);
}
/* flat, natural, sharp: as bold as the letters */
void Panel::sign(juce::Graphics &g, juce::Point<float> c, int kind, float s, bool hot) const
{
    juce::Path p; auto line = [&](float a, float b, float x, float y, float w) { juce::Path q; q.startNewSubPath(c.x + a * s, c.y + b * s); q.lineTo(c.x + x * s, c.y + y * s); juce::PathStrokeType(w * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath(q, q); p.addPath(q); };
    if (kind < 0) { line(-2.6f, -9, -2.6f, 5.4f, 1.7f); juce::Path q; q.addCentredArc(c.x - s, c.y + 1.8f * s, 3.5f * s, 3.5f * s, 0, -.44f, 3.49f, true); juce::PathStrokeType(1.9f * s, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath(q, q); p.addPath(q); }
    else if (kind > 0) { for (float q : { -2.1f, 2.1f }) line(q, -7, q, 7, 1.5f); for (float q : { -2.4f, 2.8f }) line(-4.6f, q + 1.3f, 4.6f, q - 1.3f, 2.1f); }
    else { line(-2.4f, -8, -2.4f, 3.6f, 1.5f); line(2.4f, -3.6f, 2.4f, 8, 1.5f); for (float q : { -3.f, 3.f }) line(-2.4f, q + .8f, 2.4f, q - .8f, 2); }
    if (!hot) { g.setColour(PALE.brighter(.22f)); g.fillPath(p); return; } g.setColour(GLOW.withAlpha(.055f)); for (float w = 1.4f; w < 14; w += 1.4f) g.strokePath(p, juce::PathStrokeType(w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); g.setColour(HOT); g.fillPath(p);
}
void Panel::hotText(juce::Graphics &g, const juce::String &t, juce::Point<float> c, float h, float kern, float level, float most) const
{
    const float w0 = juce::GlyphArrangement::getStringWidth(font(h, kern), t) - kern * h; if (w0 > most) h *= most / w0; const float w = juce::jmin(w0, most);
    /* its glow: the writing twice out of focus, kept until it says something else */
    const float k = juce::jlimit(.5f, 1.5f, (float)px * .5f), rim = 18; const juce::String key = t + "/" + juce::String(h, 1) + "/" + juce::String(k, 2); auto *at = &glows[0]; for (auto &q : glows) { if (q.key == key) { at = &q; break; } if (q.used < at->used) at = &q; }
    if (at->key != key) {
        const int gw = juce::roundToInt((w + 2 * rim) * k), gh = juce::roundToInt((h + 2 * rim) * k); auto soft = pics::blank(gw, gh); { juce::Graphics q(soft); q.addTransform(juce::AffineTransform::scale(k)); q.setColour(juce::Colours::white); write(q, t, { (float)gw / k * .5f, (float)gh / k * .5f }, h, kern); }
        const size_t n = (size_t)(gw * gh); std::vector<float> a(n), sum(n); juce::Image::BitmapData b(soft, juce::Image::BitmapData::readWrite); for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) a[(size_t)(y * gw + x)] = (float)b.getPixelPointer(x, y)[juce::PixelARGB::indexA];
        auto blur = [&](float sigma) { std::vector<float> o((size_t)(2 * (int)(3 * sigma) + 1)), z(n); const int R = (int)o.size() / 2; float all = 0; for (int i = -R; i <= R; i++) all += o[(size_t)(i + R)] = std::exp(-.5f * (float)(i * i) / (sigma * sigma)); for (auto &v : o) v /= all;
            for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { float v = 0; for (int i = juce::jmax(-R, -x); i <= juce::jmin(R, gw - 1 - x); i++) v += o[(size_t)(i + R)] * a[(size_t)(y * gw + x + i)]; z[(size_t)(y * gw + x)] = v; }
            for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { float v = 0; for (int i = juce::jmax(-R, -y); i <= juce::jmin(R, gh - 1 - y); i++) v += o[(size_t)(i + R)] * z[(size_t)((y + i) * gw + x)]; sum[(size_t)(y * gw + x)] += v * (sigma < 3 * k ? .60f : .85f); } }; blur(1.8f * k); blur(5.2f * k);
        for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { const int v = (int)juce::jmin(255.0f, sum[(size_t)(y * gw + x)]); ((juce::PixelARGB *)b.getPixelPointer(x, y))->setARGB((uint8_t)v, (uint8_t)v, (uint8_t)(v * 176 / 255), (uint8_t)(v * 84 / 255)); }
        at->key = key; at->im = pics::finished(soft); }
    at->used = ++glowClock; g.setOpacity(level); g.drawImage(at->im, juce::Rectangle<float>((float)at->im.getWidth() / k, (float)at->im.getHeight() / k).withCentre(c));
    g.setColour(HOT.withAlpha(level)); write(g, t, c, h, kern, w + 1);
}
void Panel::paint(juce::Graphics &g)
{
    if (back.isValid()) exact(g, back, {}, W, 1); else g.fillAll(NIGHT);
    for (auto *w : words) if (w->lamp.shown > .004f && g.getClipBounds().toFloat().intersects(w->lamp.box)) w->lamp.draw(g, w->lamp.shown);
    if (!g.getClipBounds().intersects(DISPLAY)) return;
    hotText(g, shown >= 0 ? juce::String(DEF[shown].name) + "   " + shownAs(shown, proc.value(shown)) : note.isNotEmpty() ? note : soundName(), NAME.toFloat().getCentre().translated(0, .5f), 20, 0.10f, 1, (float)NAME.getWidth() - 6);
    auto arrow = [&](juce::Rectangle<int> b, float d) { const auto c = b.getCentre().toFloat(); juce::Path p; p.addTriangle(c.x - d * 5, c.y - 6.5f, c.x - d * 5, c.y + 6.5f, c.x + d * 6, c.y); g.setColour(GLOW.withAlpha(.040f)); for (float w = 1.5f; w < 17; w += 1.5f) g.strokePath(p, juce::PathStrokeType(w, juce::PathStrokeType::curved)); g.setColour(HOT); g.fillPath(p); };
    arrow(PREV, -1); arrow(NEXT, 1); hotText(g, entry.isVisible() ? "OK" : "SAVE", SAVE.toFloat().getCentre().translated(-4, .5f), 15, 0.08f, .95f);
}
void Panel::show(int p) { shown = p; repaint(DISPLAY.expanded(2)); }
void Panel::say(const juce::String &t, double ms) { note = t; noteEnd = juce::Time::getMillisecondCounterHiRes() + ms; repaint(DISPLAY.expanded(2)); }
void Panel::choose(int pr, int v)
{
    auto *p = proc.param(pr); const float to = p->convertTo0to1((float)v); if (std::abs(to - p->getValue()) > 1e-6f) { swtd::gestureTouch(this, p); p->setValueNotifyingHost(to); }
    say(pr == KIND || pr == HARP ? shownAs(pr, (float)v) + (pr == HARP ? " HARP" : "") : juce::String(DEF[pr].name) + "   " + shownAs(pr, (float)v));
}
/* the row: the built-in sounds, then the player's own */
void Panel::step(int d)
{
    done(false); const auto own = userpresets::names(); const int f = proc.getNumPrograms(), n = f + own.size(); const auto u = proc.userName(); const int at = u.isNotEmpty() && own.contains(u) ? f + own.indexOf(u) : proc.program.load(), to = (at + d + n) % n;
    if (to < f) proc.setCurrentProgram(to); else userpresets::load(proc, own[to - f]);
}
void Panel::askName() { entry.setText(proc.userName(), false); entry.setVisible(true); entry.grabKeyboardFocus(); repaint(DISPLAY); }
void Panel::done(bool keep)
{
    if (!entry.isVisible()) return;
    const auto t = entry.getText(); if (keep && t.trim().isEmpty()) return;
    entry.setVisible(false); repaint(DISPLAY);
    if (keep) { note = userpresets::save(proc, t, proc.userName()).isNotEmpty() ? "SAVED" : "NOT SAVED"; noteEnd = juce::Time::getMillisecondCounterHiRes() + 1300; }
}
void Panel::menu()
{
    enum { ASK = 1, OVER, DEL, OPEN, FACTORY = 100, OWN = 1000 }; const auto u = proc.userName(); const auto own = userpresets::names(); juce::PopupMenu m;
    for (int i = 0; i < proc.getNumPrograms(); i++) m.addItem(FACTORY + i, proc.getProgramName(i), true, u.isEmpty() && i == proc.program);
    if (!own.isEmpty()) { m.addSectionHeader("YOUR SOUNDS"); for (int i = 0; i < own.size(); i++) m.addItem(OWN + i, own[i], true, own[i] == u); }
    m.addSeparator(); if (u.isNotEmpty()) m.addItem(OVER, "Save \"" + u + "\""); m.addItem(ASK, "Save as..."); if (u.isNotEmpty() && own.contains(u)) { juce::PopupMenu d; d.addItem(DEL, "Yes, delete it"); m.addSubMenu("Delete \"" + u + "\"", d); } m.addItem(OPEN, "Open the folder");
    juce::Component::SafePointer<Panel> me(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(DISPLAY)), [me, own, u](int r) {
        if (me == nullptr || r == 0) return;
        auto &p = me->proc;
        if (r >= OWN) userpresets::load(p, own[r - OWN]);
        else if (r >= FACTORY) p.setCurrentProgram(r - FACTORY);
        else if (r == ASK) me->askName();
        else if (r == OVER) { me->note = userpresets::save(p, u, u).isNotEmpty() ? "SAVED" : "NOT SAVED"; me->noteEnd = juce::Time::getMillisecondCounterHiRes() + 1300; me->repaint(DISPLAY); }
        else if (r == DEL) { userpresets::file(u).moveToTrash(); p.setCurrentProgram(p.program); }
        else if (r == OPEN) { userpresets::folder().createDirectory(); userpresets::folder().startAsProcess(); }
    });
}
juce::String Panel::at(juce::Point<int> p) const { return SAVE.contains(p) ? "SAVE" : DISPLAY.contains(p) ? "THE DISPLAY" : ""; }
void Panel::mouseDown(const juce::MouseEvent &e)
{
    const auto at = e.getPosition();
    if (SAVE.contains(at)) { if (entry.isVisible()) done(true); else askName(); }
    else if (PREV.contains(at)) step(-1);
    else if (NEXT.contains(at)) step(1);
    else if (DISPLAY.contains(at)) menu();
    else done(false);
}
/* the two helpers are gold like the writing */
void Help::paint(juce::Graphics &g)
{
    const auto c = getLocalBounds().toFloat().reduced(1.5f); if (isMouseOver()) { g.setColour(GLOW.withAlpha(.30f)); g.fillEllipse(c); }
    g.setColour(GOLD.withAlpha(.92f)); g.drawEllipse(c.reduced(.8f), 1.8f); if (auto *p = dynamic_cast<Panel *>(getParentComponent())) p->write(g, "?", c.getCentre(), 18, 0);
}
void Cup::paint(juce::Graphics &g)
{
    const auto c = getLocalBounds().toFloat().reduced(1.5f); if (isMouseOver()) { g.setColour(GLOW.withAlpha(.30f)); g.fillEllipse(c); } g.setColour(GOLD.withAlpha(.92f)); g.drawEllipse(c.reduced(.8f), 1.9f);
    const float w = c.getWidth() * .54f, h = w * 14 / 16; const auto b = c.withSizeKeepingCentre(w, h).translated(.6f, .6f); const auto tf = juce::AffineTransform::scale(w / 16, h / 14).translated(b.getX(), b.getY()); juce::Path cup, handle;
    cup.startNewSubPath(1.2f, 3.6f); cup.lineTo(11.8f, 3.6f); cup.lineTo(11.8f, 8.0f); cup.quadraticTo(11.8f, 12.2f, 8.0f, 12.2f); cup.lineTo(5.0f, 12.2f); cup.quadraticTo(1.2f, 12.2f, 1.2f, 8.0f); cup.closeSubPath(); cup.addRoundedRectangle(0.4f, 2.4f, 12.2f, 1.5f, 0.75f);
    handle.startNewSubPath(12, 4.8f); handle.lineTo(13.2f, 4.8f); handle.quadraticTo(15.0f, 4.8f, 15.0f, 6.4f); handle.quadraticTo(15.0f, 8.1f, 13.2f, 8.1f); handle.lineTo(12, 8.1f); g.fillPath(cup, tf); g.strokePath(handle, juce::PathStrokeType(1.7f * w / 16), tf);
}
void Panel::tick(float dt)
{
    if (const int b = proc.beat(); b != beatSeen) { beatSeen = b; quiet = 0; } else quiet += dt;      /* the host stopped asking for sound in the middle of a tone: nobody plays */
    strings.step(dt); pedals.step(); for (auto *w : words) w->step(dt); for (auto *b : beads) b->step(dt);
    for (auto *c : controls) { auto *p = proc.param(c->param); if (std::abs(p->getValue() - c->drawn) > 1e-5f) { c->repaint(); if (c->param == shown) repaint(DISPLAY); } else if (proc.midiLearn.isLearning(p->getParameterIndex())) c->repaint(); }
    if (note.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() > noteEnd) { note = {}; repaint(DISPLAY); }
    if (seen != soundName()) { seen = soundName(); repaint(DISPLAY); }
}
void Panel::timerCallback() { const double now = juce::Time::getMillisecondCounterHiRes(); const float dt = last > 0 ? (float)juce::jlimit(0.001, 0.05, (now - last) * 0.001) : 0.016f; last = now; tick(dt); }

EngelbertEditor::EngelbertEditor(EngelbertProcessor &p) : AudioProcessorEditor(p), panel(p), zoom(*this, panel, Panel::W, Panel::H, HOT, NIGHT), proc(p)
{
    addAndMakeVisible(panel); zoom.setSections(Panel::sections());
    setResizable(true, true); setResizeLimits(Panel::W * 2 / 5, Panel::H * 2 / 5, Panel::W * 2, Panel::H * 2); getConstrainer()->setFixedAspectRatio((double)Panel::W / Panel::H);
    const bool kept = proc.uiScale > 0.1; double s = kept ? proc.uiScale : winsize::last(0);
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) { const auto a = d->userArea; const double part = s > 0.1 ? 0.92 : 0.70, most = juce::jmin(a.getWidth() * part / Panel::W, a.getHeight() * part / Panel::H); s = s > 0.1 ? juce::jmin(s, most) : juce::jmin(1.0, most); }
    if (s <= 0.1) s = 0.8;
    s = juce::jlimit(0.4, 2.0, s); setSize(juce::roundToInt(Panel::W * s), juce::roundToInt(Panel::H * s)); ready = true; sharp();
    tips = std::make_unique<swtd::Tips>(this, "engelbert", kTips);
    tips->setFinder([this](juce::Component &c, juce::Point<int> at) {
        swtd::Found f; if (auto *k = dynamic_cast<eb_ui::Control *>(&c)) { f.param = proc.param(k->param); f.label = DEF[k->param].name; }
        else if (auto *b = dynamic_cast<eb_ui::Bead *>(&c)) f.label = DEF[b->param].name;
        else if (auto *w = dynamic_cast<eb_ui::Word *>(&c)) f.label = DEF[w->param].name;
        else if (&c == &panel.pedals) f.label = panel.pedals.who(at) >= eb_ui::Pedals::NAME ? "THE SCALE" : "THE PEDALS";
        else if (&c == &panel.strings) f.label = "THE STRINGS";
        else if (&c == &panel) f.label = panel.at(at);
        return f; });
    values = std::make_unique<swtd::ValueEntry>(this, *tips);
    welcome::firstRun("ENGELBERT", false);
    if (welcome::pending("ENGELBERT")) {
        welcome::Card::Info i; i.plugin = "ENGELBERT"; i.title = "ENGELBERT"; i.signature = { "CHOIR LOFT", "ON THE KNEE", "FALLEN ANGEL" }; i.glow = GLOW;
        card = std::make_unique<welcome::Card>(i); card->onClose = [me = juce::Component::SafePointer<EngelbertEditor>(this)] { if (me != nullptr) me->card.reset(); }; addAndMakeVisible(*card); card->setBounds(getLocalBounds());
    }
}
EngelbertEditor::~EngelbertEditor() { stopTimer(); if (proc.uiScale > 0.1) winsize::remember(proc.uiScale); }
double EngelbertEditor::wanted() const
{
    double screen = 1; if (auto *d = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds())) screen = d->scale;
    return juce::jlimit(0.3, 2.5, (double)getWidth() / Panel::W * screen * (double)juce::jmax(0.1f, juce::Component::getApproximateScaleFactorForComponent(this)));
}
void EngelbertEditor::timerCallback()      /* also when the window moves to a screen with other pixels; under a section zoom the pictures are made larger, once it has arrived */
{
    const double s = wanted(), at = zoom.zoomedSection() < 0 ? s : juce::jlimit(s, juce::jmax(s, 2.0), s * panel.getTransform().mat00 * Panel::W / juce::jmax(1, getWidth()));
    if (std::abs(at - nearBefore) < 1e-4 || nearBefore <= 0) panel.fit(at);
    nearBefore = at; startTimer(150);
}
void EngelbertEditor::resized()
{
    const float s = (float)getWidth() / (float)Panel::W; panel.setTopLeftPosition(0, 0); zoom.resized(); if (card != nullptr) card->setBounds(getLocalBounds());
    if (ready) { proc.uiScale = s; startTimer(160); }       /* while it is drawn larger the pictures only stretch */
}
