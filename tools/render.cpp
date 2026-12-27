/* events in, sound out: render <seconds> <events> <out.f32> [name=value ...]; an event is: t type(1 pluck, 0 hand on the string, 2 pedals, 3 hand on all) key value */
#include "../src/Player.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
struct Ev { double t; int a, m; double v; };
int main(int c, char **a) { std::vector<Ev> e; Ev x; FILE *f = std::fopen(a[2], "r"); while (std::fscanf(f, "%lf %d %d %lf", &x.t, &x.a, &x.m, &x.v) == 4) e.push_back(x); std::fclose(f); std::stable_sort(e.begin(), e.end(), [](auto &p, auto &q) { return p.t < q.t; });
    std::map<std::string, float> o; for (int i = 4; i < c; i++) { std::string s = a[i]; const auto p = s.find('='); o[s.substr(0, p)] = (float)std::atof(s.c_str() + p + 1); } eb::Voicing v; eb::Settings q; auto set = [&](const char *n, float &d) { if (o.count(n)) d = o[n]; };
    set("finger", v.finger); set("dynamic", v.dynamic); set("ring", v.ring); set("halo", v.halo); set("human", v.human); set("air", v.air); set("width", v.width); set("gain", q.level); set("stage", q.stage); set("hall", q.hall); set("time", q.hallTime); set("tone", q.hallTone); set("warm", q.warm); set("tape", q.tape); const bool raw = o.count("raw");
    const double sr = o.count("sr") ? o["sr"] : 48000; auto P = std::make_unique<eb::Player>(); P->prepare(sr, v, q); P->choose(o.count("harp") ? (int)o["harp"] : 0); if (o.count("take")) P->strings().only = (int)o["take"]; const long N = (long)(std::atof(a[1]) * sr); std::vector<float> L((size_t)N), R((size_t)N), y((size_t)N * 2); size_t i = 0; auto t0 = std::chrono::steady_clock::now(); int most = 0;
    for (long n = 0; n < N;) { while (i < e.size() && e[i].t * sr <= n) { auto &x = e[i++]; auto &h = P->strings(); if (x.a == 1) h.pluck(x.m, (float)x.v); else if (x.a == 0) h.mute(x.m, (float)x.v); else if (x.a == 2) h.scale((unsigned)x.m); else h.muteAll((float)x.v); }
        long to = std::min(N, n + 256); if (i < e.size()) to = std::min(to, std::max(n + 1, (long)std::ceil(e[i].t * sr))); if (raw) P->strings().render(&L[(size_t)n], &R[(size_t)n], (int)(to - n)); else P->render(&L[(size_t)n], &R[(size_t)n], (int)(to - n)); most = std::max(most, P->strings().sounding()); n = to; }
    const double tr = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); float pk = 0; for (size_t n = 0; n < (size_t)N; n++) { y[n * 2] = L[n]; y[n * 2 + 1] = R[n]; pk = std::max(pk, std::max(std::fabs(L[n]), std::fabs(R[n]))); }
    f = std::fopen(a[3], "wb"); std::fwrite(y.data(), 4, y.size(), f); std::fclose(f); std::fprintf(stderr, "load %.1f %% of one core, most strings %d, peak %.3f\n", tr / std::atof(a[1]) * 100, most, pk); }
