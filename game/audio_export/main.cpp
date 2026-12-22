// Writes the game's sound clips as 48 kHz 16 bit WAV files plus manifest.tsv. Usage: audio_export <output folder>
// The recipes, gains and seeds come from src/film/audio.cpp; comments give the film time (seconds) of each one.
// One change of balance: creak layers under a knock are about 12 dB louder than in the film, where they are hard to hear.
#include "film_synth.h"
#include <map>

// ---------------------------------------------------------------- the film's buses
enum BusType { HELMET, ROOM, HALL, GARDEN, UI, CONTACT, DRY };   // CONTACT: outside contact heard in the cockpit, helmet filter plus cockpit reverb
static void applyBus(Bus& b, BusType t) {
    for (V* v : {&b.l, &b.r}) {
        if (t == HELMET || t == CONTACT) { run(*v, LP(2300)); run(*v, HP(32)); }
        if (t == ROOM) run(*v, LP(6500));
        if (t == HALL) run(*v, LP(7000));
        run(*v, HP(24));   // removes DC
    }
    if (t == ROOM || t == CONTACT) reverb(b, .28f, .45f, .22f, .55f);
    if (t == HALL) reverb(b, 1.25f, .38f, .42f, 1.25f);
    if (t == GARDEN) reverb(b, .55f, .40f, .26f, 1.0f);
    if (t == UI) reverb(b, .30f, .4f, .16f, .8f);
}

// ---------------------------------------------------------------- clips
constexpr float FILM_PRE = 1.75f;   // the film mix multiplies every bus by this
constexpr int PAD = 4800;           // samples of extra loop material before and after each loop
struct Clip { std::string name; V l, r; bool stereo = false, loop = false; int group = 0; float target = 0, gain = 1, filmLevel = 0; };
static std::vector<Clip> clips;
static float db(float x) { return 20 * log10f(fmaxf2(x, 1e-9f)); }
static float peakOf(const V& v) { float p = 0; for (float x : v) p = std::max(p, fabsf(x)); return p; }
// loudest 20 ms, used to level the variants of one sound against each other
static float burstRms(const V& v) { int w = N(.02f); double s = 0, m = 0; for (int i = 0; i < (int)v.size(); i++) { s += (double)v[i] * v[i]; if (i >= w) s -= (double)v[i - w] * v[i - w]; m = std::max(m, s); } return (float)sqrt(m / w); }
static void scale(V& v, float g) { for (auto& x : v) x *= g; }

// fade the last part of a component: the film's functions stop at a small non-zero level
static V tail(V v, float part = .25f) { env(v, [&](float, float u) { return 1 - smoothstep(1 - part, 1, u); }); return v; }

// One-shot. target: peak in dBFS. Clips that share a group (> 0) get equal loudness, the loudest peak of the group meets the target.
static void shot(const std::string& name, Bus b, BusType bus, float target, float gain, int group = 0) {
    applyBus(b, bus); Clip c; c.name = name; c.l = std::move(b.l); c.group = group; c.target = target; c.gain = gain; c.filmLevel = peakOf(c.l) * FILM_PRE;
    float pk = peakOf(c.l), floor = pk * powf(10.f, -56.f / 20); int end = (int)c.l.size(); while (end > 1 && fabsf(c.l[end - 1]) < floor) end--;
    end = std::min((int)c.l.size(), end + N(.004f)); c.l.resize(end); int fo = std::min(N(.04f), end / 5), fi = 16;
    for (int i = 0; i < fo; i++) c.l[end - 1 - i] *= smoothstep(0, 1, (float)i / fo);
    for (int i = 0; i < fi; i++) c.l[i] *= (float)i / fi;
    clips.push_back(std::move(c));
}

// ---------------------------------------------------------------- loops
// Every loop is periodic by construction, so no crossfade is needed: the noise repeats after n samples, tones and wobbles are
// moved to the nearest whole number of cycles per loop, and filters and reverb run for two periods before the third is kept.
struct Loop {
    int n; float P; explicit Loop(float sec) : n((int)lroundf(sec * SR)), P(sec) {}
    double q(double f) const { return std::round(f * P) / P; }
    float cyc(double f, int i) const { double x = q(f) * i / SR; return (float)(x - std::floor(x)); }
    float sine(double f, int i, float ph = 0) const { return sinf(TAU * cyc(f, i) + ph); }
    float wob(float rate, int i, float seed) const { float R = rate * P / TAU, a = TAU * i / n; return gnoise(v3(R * cosf(a), R * sinf(a), seed + .37f)); }   // the film's gnoise walked round a circle
    V noise(uint32_t s) const { Rnd r(s); V v(n); for (auto& x : v) x = r.n(); return v; }
    template <class F> V make(F f) const { V v(n); for (int i = 0; i < n; i++) v[i] = f(i); return v; }
};
static V settle(const V& x, std::vector<Bq> f) { V o(x.size()); for (int k = 0; k < 3; k++) for (size_t i = 0; i < x.size(); i++) { float y = x[i]; for (auto& b : f) y = b(y); if (k == 2) o[i] = y; } return o; }
static void mix(V& a, const V& b, float g) { for (size_t i = 0; i < a.size(); i++) a[i] += b[i] * g; }

// periodic versions of the film's fanBed, servo, creak
static V fanLoop(const Loop& L, float hz, float cut, uint32_t s) {
    V v = settle(L.noise(s), {LP(cut), LP(cut * 1.6f), HP(60)});
    for (int i = 0; i < L.n; i++) v[i] = v[i] * 2.4f * (1 + .08f * L.sine(.37, i)) + .10f * L.sine(hz, i) + .06f * L.sine(hz * 2.01, i) + .035f * L.sine(hz * 6.03, i) * (1 + .3f * L.sine(.8, i));
    return v;
}
static V servoLoop(const Loop& L, float f0, uint32_t s) {
    V n = settle(L.noise(s), {BP(3800, 1.2f)}); std::vector<double> ph(L.n); double sum = 0;
    for (int i = 0; i < L.n; i++) { ph[i] = sum; sum += f0 * (1 + .012 * L.wob(13, i, (float)s) + .004 * L.sine(31, i)) / SR; }
    double k = std::round(sum) / sum, c = std::round(sum); for (auto& p : ph) p *= k;   // whole number of turns per loop
    auto s1 = [&](double mul, int i, float a = 0) { double m = std::round(mul * c) / c, x = m * ph[i]; return sinf(TAU * (float)(x - std::floor(x)) + a); };
    V v(L.n); for (int i = 0; i < L.n; i++) { float w = s1(1, i) * .5f + .28f * s1(2, i, .4f) + .16f * s1(3.02, i) + .10f * s1(5.01, i); w *= 1 + .35f * s1(.137, i); v[i] = w * .55f + n[i] * .9f; } return v;
}
static V creakLoop(const Loop& L, float f, float rate, uint32_t s) {
    Rnd r(s); V ex(L.n, 0), o(L.n, 0); float t = .01f;
    while (t < L.P - .02f) { int i = (int)(t * SR); float rr = rate * (1 + .8f * L.wob(3.f, i, (float)s)); ex[i] += r.r(.4f, 1.f) * (.65f + .35f * L.wob(1.6f, i, s + 9.f)); t += 1.f / fmaxf2(6.f, rr) * r.r(.75f, 1.3f); }
    float fm[6] = {1, 1.62f, 2.41f, 3.3f, 4.7f, 6.3f}; for (int k = 0; k < 6; k++) mix(o, settle(ex, {BP(f * fm[k] * r.r(.95f, 1.05f), 26)}), 14.f / (1 + k * .55f)); return o;
}
// ITU-R BS.1770 K weighting (48 kHz coefficients), measured over one settled period
static float lufs(const std::vector<const V*>& ch) {
    double sum = 0; Bq a{1.53512485958697f, -2.69169618940638f, 1.19839281085285f, -1.69065929318241f, .73248077421585f}, b{1, -2, 1, -1.99004745483398f, .99007225036621f};
    for (const V* v : ch) { V k = settle(*v, {a, b}); double s = 0; for (float x : k) s += (double)x * x; sum += s / k.size(); } return -.691f + 10 * log10f((float)sum);
}
static void loop(const std::string& name, V l, V r, BusType bus, float targetLufs, float gain, float filmGain) {
    bool st = !r.empty(); int n = (int)l.size(); Bus b(1); b.l.clear(); b.r.clear(); if (!st) r = l;
    for (int k = 0; k < 3; k++) { b.l.insert(b.l.end(), l.begin(), l.end()); b.r.insert(b.r.end(), r.begin(), r.end()); }
    applyBus(b, bus); Clip c; c.name = name; c.loop = true; c.stereo = st; c.gain = gain; c.l.assign(b.l.end() - n, b.l.end()); if (st) c.r.assign(b.r.end() - n, b.r.end());
    std::vector<const V*> ch = {&c.l}; if (st) ch.push_back(&c.r); float now = lufs(ch), g = powf(10.f, (targetLufs - now) / 20); c.filmLevel = filmGain > 0 ? now + db(filmGain * FILM_PRE) : 0;
    scale(c.l, g); scale(c.r, g); c.target = targetLufs; float pk = std::max(peakOf(c.l), peakOf(c.r)); if (pk > .7f) printf("WARNING %s peaks at %.1f dBFS\n", name.c_str(), db(pk)); clips.push_back(std::move(c));
}

// ---------------------------------------------------------------- output
static void writeWav(const std::string& path, const Clip& c) {
    int n = (int)c.l.size(), ch = c.stereo ? 2 : 1, total = c.loop ? n + 2 * PAD : n; std::vector<int16_t> q((size_t)n * ch), o((size_t)total * ch); Rnd d(9);
    for (int i = 0; i < n; i++) for (int k = 0; k < ch; k++) { float x = (k ? c.r : c.l)[i]; if (!std::isfinite(x)) { printf("ERROR %s: not finite\n", c.name.c_str()); exit(1); } bool edge = !c.loop && (i == 0 || i == n - 1); q[(size_t)i * ch + k] = (int16_t)lroundf(clampf(x * 32767.f + (edge ? 0 : d.n() * .5f), -32767, 32767)); }
    for (int i = 0; i < total; i++) { int j = c.loop ? (i - PAD + n) % n : i; for (int k = 0; k < ch; k++) o[(size_t)i * ch + k] = q[(size_t)j * ch + k]; }
    FILE* f = fopen(path.c_str(), "wb"); if (!f) { printf("ERROR cannot write %s\n", path.c_str()); exit(1); }
    uint32_t bytes = (uint32_t)(o.size() * 2), riff = 36 + bytes, sr = SR, br = SR * 2 * ch, sz = 16; uint16_t fmt = 1, nch = (uint16_t)ch, al = (uint16_t)(2 * ch), bits = 16;
    fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&sz, 4, 1, f); fwrite(&fmt, 2, 1, f); fwrite(&nch, 2, 1, f); fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f); fwrite(&al, 2, 1, f); fwrite(&bits, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&bytes, 4, 1, f); fwrite(o.data(), 2, o.size(), f); fclose(f);
}

int main(int argc, char** argv) {
    if (argc < 2) { printf("usage: audio_export <output folder>\n"); return 1; }
    std::string out = argv[1]; Rnd r(5); auto num = [](const char* s, int i) { return std::string(s) + "_" + std::to_string(i + 1); };

    // ---- breathing, through the helmet
    const float inLen[4] = {1.58f, 1.33f, 1.46f, 1.66f}, outLen[4] = {2.02f, 1.70f, 1.88f, 2.12f};
    for (int i = 0; i < 4; i++) { Bus b(2.5f); b.add(breath(inLen[i], true, 100 + i), 0, .30f * .8f); shot(num("breath_in_calm", i), b, HELMET, -10.5f, .45f, 1); }
    for (int i = 0; i < 4; i++) { Bus b(2.5f); b.add(breath(outLen[i], false, 200 + i), 0, .30f); shot(num("breath_out_calm", i), b, HELMET, -9.5f, .50f, 2); }
    for (int i = 0; i < 2; i++) { Bus b(1.5f); b.add(breath(i ? .74f : .82f, true, 120 + i), 0, .45f * .8f); shot(num("breath_in_tense", i), b, HELMET, -9, .55f, 3); }
    for (int i = 0; i < 2; i++) { Bus b(1.5f); b.add(breath(i ? .92f : 1.04f, false, 220 + i), 0, .45f); shot(num("breath_out_tense", i), b, HELMET, -8, .60f, 4); }

    // ---- loops. Lengths are multiples of 5120 samples: whole AAC frames, and whole samples when a browser resamples to 44.1 kHz.
    { Loop L(9.6f); loop("loop_suit_fan", fanLoop(L, 118, 240, 1), {}, HELMET, -28, .32f, .11f); }
    { Loop L(11.2f);   // 0 s; two upper partials added so small speakers carry it
      loop("loop_exterior_hum", L.make([&](int i) { float w = 2 * L.sine(.11, i); return (L.sine(41, i, w) * .6f + L.sine(61.7, i) * .3f + L.sine(82, i, 2 * w) * .10f + L.sine(123.4, i) * .06f) * (1 + .15f * L.wob(.5f, i, 3)); }), {}, HELMET, -30, .40f, .055f); }
    { Loop L(9.6f); V v = fanLoop(L, 172, 900, 2);   // 10 s, with the CRT's mains hum and line whistle
      mix(v, L.make([&](int i) { return L.sine(7867, i) * .06f + L.sine(120, i) * .5f + .2f * L.sine(360, i); }), .12f); loop("loop_cockpit_fan", v, {}, ROOM, -27, .50f, .10f); }
    { Loop L(9.6f); V v = fanLoop(L, 49, 170, 82), a = settle(L.noise(83), {BP(620, .5f), LP(1800)});   // 20 s, plus a thin layer of moving air
      for (int i = 0; i < L.n; i++) v[i] += a[i] * .16f * (1 + .35f * L.wob(.45f, i, 7)); loop("loop_corridor_air", v, {}, HALL, -28, .35f, .10f); }
    { Loop L(8.0f);   // 30 s: 100 Hz and its harmonics only, no reverb, so it can be pitched down
      loop("loop_avionics_hum", L.make([&](int i) { return L.sine(100, i) * .5f + .3f * L.sine(200, i) + .22f * L.sine(400, i) + .08f * L.sine(1100, i); }), {}, DRY, -27, .40f, .050f); }
    { Loop L(11.2f); V a = fanLoop(L, 92, 1200, 170), b = fanLoop(L, 131, 700, 171), l(L.n, 0), rr(L.n, 0); auto pan = [&](const V& v, float g, float p) { float x = (p + 1) * PI / 4; mix(l, v, cosf(x) * g * 1.414f); mix(rr, v, sinf(x) * g * 1.414f); };
      pan(a, .072f, -.45f); pan(b, .045f, .65f); loop("loop_greenhouse_fans", l, rr, GARDEN, -26, .60f, 1); }   // 44 s
    { Loop L(9.6f); V ch[2]; for (int k = 0; k < 2; k++) { V w = L.noise(172 + 50 * k), a = settle(w, {BP(1100, .9f)}), b = settle(w, {BP(2600, 1.2f)}); ch[k] = L.make([&](int i) { return (a[i] + .6f * b[i]) * (.5f + .5f * fmaxf2(0, L.wob(11, i, 1 + 20.f * k) + .4f * L.wob(37, i, 4 + 20.f * k))); }); }
      V l = ch[0], rr = ch[1]; mix(l, ch[1], .3f); mix(rr, ch[0], .3f); loop("loop_leaf_rustle", l, rr, GARDEN, -30, .35f, .040f); }   // 44.6 s
    { Loop L(8.0f); V a = settle(L.noise(290), {LP(130)}), b = settle(L.noise(291), {BP(250, .6f)});   // 68 s: the tow burn, continuous
      loop("loop_tug_main", L.make([&](int i) { return (a[i] * 1.1f + b[i] * .10f) * (1 + .22f * L.wob(6, i, 2)) + .10f * (L.sine(36, i) * .5f + L.sine(54.3, i, L.sine(.2, i)) * .35f); }), {}, HELMET, -24, .65f, 1); }
    { Loop L(6.4f); V a = settle(L.noise(320), {BP(480, .7f)}), b = settle(L.noise(321), {LP(150)});   // 10.5 s: the RCS jets held open
      loop("loop_rcs", L.make([&](int i) { return (a[i] * 2.2f * .06f + b[i] * .30f) * (1 + .10f * L.sine(17, i) + .18f * L.wob(9, i, 6)); }), {}, HELMET, -26, .45f, 1); }
    { Loop L(8.0f); V m = servoLoop(L, 197, 201), k(L.n, 0); Rnd t(12); for (int i = 0; i < 120; i++) { V c = tail(clunk(t.r(480, 700), .5f, .018f, 210 + i, .08f)); int o = N(i * L.P / 120 + t.r(0, .004f)); for (size_t j = 0; j < c.size(); j++) k[(o + j) % L.n] += c[j] * .5f; }
      for (int i = 0; i < L.n; i++) m[i] = m[i] * .8f + k[i] * .55f; loop("loop_robot_drive", m, {}, GARDEN, -26, .60f, .13f); }   // 56 s
    { Loop L(6.4f); V v = settle(L.noise(456), {BP(5400, .7f)}); for (int i = 0; i < L.n; i++) v[i] *= 2.2f * (.85f + .15f * L.wob(30, i, 2)); loop("loop_mist_spray", v, {}, GARDEN, -28, .75f, .052f); }   // 45.6 s
    { Loop L(9.6f); loop("loop_crank_creak", creakLoop(L, 170, 28, 160), {}, HALL, -28, .45f, .16f); }   // 42.5 s

    // ---- docking
    { Bus b(1.0f); b.add(click(340, 1500, .5f), 0, .06f); b.add(tail(thud(64, .05f, 300)), .015f, .20f); b.add(tail(hiss(.16f, 700, 300, 320)), .015f, .035f); shot("rcs_pulse", b, CONTACT, -8, .45f); }
    { Bus b(3); b.add(tail(thud(46, .22f, 40)), 0, .85f); b.add(tail(clunk(210, .72f, .20f, 41)), .005f, .28f); b.add(tail(creak(1.0f, 140, 26, 42)), .20f, .32f); shot("dock_contact", b, CONTACT, -3, 1.0f); }   // 18.35 s
    { Bus b(3); b.add(tail(thud(54, .15f, 43)), 0, .80f); b.add(tail(clunk(235, .75f, .16f, 44)), .004f, .34f);   // too hard: knock, scrape, second knock
      V s = noise(.85f, 45); Bq f1 = BP(640, .9f), f2 = BP(1500, 1.4f); for (auto& x : s) x = f1(x) + .5f * f2(x); env(s, [](float t, float u) { return win(u, .08f, .45f) * (.45f + .55f * fmaxf2(0, gnoise(v3(t * 34, 5, .37f)) + .3f)); }); b.add(s, .05f, .75f);
      b.add(tail(creak(.8f, 230, 60, 46)), .06f, .90f); b.add(tail(thud(62, .08f, 47)), .47f, .38f); b.add(tail(clunk(310, .66f, .10f, 48)), .475f, .16f); shot("dock_bounce", b, CONTACT, -3, 1.0f); }
    { Bus b(2); for (int i = 0; i < 12; i++) b.add(tail(clunk(330 + 23.f * (i % 5), .62f, .07f, 50 + i, .4f)), i * .05f, .15f); shot("latch_sequence", b, CONTACT, -6, .50f); }   // 18.4 s
    { Bus b(2); b.add(tail(thud(58, .12f, 70)), 0, .45f); b.add(tail(clunk(180, .6f, .10f, 71)), .003f, .07f); shot("hard_dock", b, CONTACT, -4, .75f); }   // 19.5 s
    { Bus b(1); b.add(beep(880, .11f), 0, .05f); shot("crt_beep", b, ROOM, -12, .30f); }
    { Bus b(1); b.add(beep(880, .11f), 0, .05f); b.add(beep(1320, .20f), .13f, .05f); shot("crt_docked", b, ROOM, -10, .30f); }   // 19.55 s
    { Bus b(1); b.add(beep(1240, .045f), 0, .030f); shot("range_beep", b, ROOM, -12, .20f); }   // 10.6 s
    { Bus b(1.6f); for (int i = 0; i < 4; i++) b.add(beep(i & 1 ? 466 : 622, .17f, .014f), i * .19f, .06f); run(b.l, LP(2600)); run(b.r, LP(2600)); shot("warning_tone", b, ROOM, -7, .45f); }

    // ---- airlock and corridor
    { Bus b(4.5f); V h = hiss(2.0f, 3400, 700, 80, .6f); env(h, [](float t, float) { return expf(-t * 1.5f) * smoothstep(0, .05f, t); }); b.add(tail(h), 0, .26f); b.add(tail(clunk(150, .7f, .30f, 81)), .04f, .22f); shot("airlock_hiss", b, HALL, -6, .80f); }   // 20 s
    for (int i = 0; i < 3; i++) {   // 24.2 s: glove cloth, palm, rail ring, a small creak from the mount
        Bus b(3); V g = noise(.5f, 87 + 7 * i); run(g, BP(900 + 90.f * (i - 1), .7f)); env(g, [&](float t, float) { return ad(t, .02f + .004f * i, .09f); });
        b.add(tail(g), 0, .40f); b.add(tail(thud(88 + 6.f * (i - 1), .06f, 88 + 20 * i)), .05f, .34f); b.add(tail(clunk(420 + 45.f * (i - 1), .5f, .16f, 89 + 20 * i)), .06f, .10f); if (i != 1) b.add(tail(creak(.6f, 260 + 25.f * i, 34, 90 + 20 * i)), .4f, .28f); shot(num("grab_rail", i), b, HALL, -7, .65f, 5); }
    for (int i = 0; i < 4; i++) {   // padded glove against panel or frame
        Bus b(2.5f); V g = noise(.25f, 600 + i); run(g, BP(620, .8f)); env(g, [&](float t, float) { return ad(t, .006f, .035f); });
        b.add(tail(g), 0, .30f); b.add(tail(thud(98 + 11.f * i, .045f, 610 + i)), .002f, .36f); b.add(tail(clunk(260 + 60.f * ((i * 3) % 4), .42f, .09f, 620 + i, .5f)), .004f, .09f); shot(num("glove_bump", i), b, HALL, -8, .50f, 6); }
    { const float f[3] = {2900, 2100, 2480}, d[3] = {.20f, .12f, .15f}; for (int i = 0; i < 3; i++) { Bus b(2.5f); b.add(tail(clunk(f[i], .55f, d[i], 91 + i, .7f)), 0, .028f); b.add(tail(clunk(f[i] * .31f, .4f, .03f, 95 + i, .2f)), 0, .012f); shot(num("object_bump", i), b, HALL, -10.2f, .20f, 7); } }   // 25.6, 27.8 s
    { const float d[4] = {1.9f, 1.2f, 1.4f, 2.0f}, f[4] = {210, 340, 180, 115}, h[4] = {19, 30, 17, 13}; const uint32_t s[4] = {83, 84, 94, 200}; for (int i = 0; i < 4; i++) { Bus b(4.5f); b.add(tail(creak(d[i], f[i], h[i], s[i])), 0, .11f); shot(num("metal_creak", i), b, HALL, -9, .22f, 8); } }   // 21.9, 26.9, 31.6, 54.6 s

    // ---- avionics bay
    for (int k = 0; k < 2; k++) { Bus b(2); b.add(click(100 + k, 1700, 1.2f), 0, .30f); b.add(tail(clunk(520, .62f, .06f, 104 + k, .4f)), .05f, .22f); shot(num("recorder_latch", k), b, HALL, -5, .55f, 9); }   // 34.32 s
    { Bus b(5); b.add(tail(thud(100, .045f, 110)), 0, .22f); V s = noise(2.8f, 111); Bq a = BP(520, 1.1f), c = BP(1900, 2.f); for (auto& x : s) x = a(x) + .5f * c(x); env(s, [](float t, float u) { return win(u, .12f, .2f) * (.55f + .45f * gnoise(v3(t * 22, 3, 0))); });   // 36 s
      b.add(s, .1f, .34f); b.add(tail(creak(2.3f, 460, 44, 112)), .2f, .20f); b.add(tail(clunk(260, .6f, .12f, 113)), 2.82f, .20f); shot("recorder_slide", b, HALL, -6, .55f); }
    for (int i = 0; i < 5; i++) { Bus b(2); b.add(beep(940 * powf(.90f, 2.f * i), .07f), 0, .040f); b.add(click(120 + 2 * i, 3300, .5f), .05f, .05f); shot(num("led_death", i), b, HALL, -9, .30f, 10); }   // 37 s: every second of the film's ten steps
    { Bus b(5); float p = 0; V v = make(2.6f, [&](float, float u) { p += lerp(520, 60, powf(u, .6f)) / SR; return (sinf(TAU * p) + .4f * sinf(TAU * 2 * p)) * (1 - u) * smoothstep(0, .1f, u); }); b.add(v, 0, .035f); shot("power_down", b, HALL, -8, .32f); }   // 37.4 s
    for (int i = 0; i < 2; i++) {   // a starter tick, a short burst of 100 Hz tube buzz, a small glass ping
        Bus b(1.8f); for (int k = 0; k <= i; k++) { float t = k * .115f; b.add(click(130 + i * 3 + k, 3100, .5f), t, .05f * (k ? .7f : 1)); V z = make(.10f, [&](float s, float u) { return tanhf(3.5f * sinf(TAU * 100 * s)) * sinf(TAU * 1300 * s) * win(u, .05f, .6f); }); b.add(z, t + .008f, .012f); }
        b.add(tail(clunk(3400 + 300.f * i, .35f, .05f, 136 + i, .3f)), .012f, .010f); shot(num("strip_tick", i), b, HALL, -10.5f, .22f, 11); }

    // ---- hatch 05
    for (int i = 0; i < 4; i++) { Bus b(2); b.add(tail(clunk(620 + 40.f * (i % 3), .55f, .03f, 140 + i, .25f)), 0, .13f); shot(num("crank_click", i), b, HALL, -8, .38f, 12); }   // 42.5 s
    { Bus b(3.5f); b.add(tail(thud(92, .05f, 131)), 0, .22f); for (int i = 0; i < 6; i++) b.add(tail(clunk(210 + 26.f * ((i * 2) % 5), .6f, .06f, 640 + i, .4f)), .03f + i * .045f, .11f); b.add(tail(clunk(120, .66f, .25f, 161)), .32f, .34f); b.add(tail(thud(70, .08f, 646)), .32f, .22f); shot("dog_bolts", b, HALL, -4, .75f); }   // 44.2 s
    { Bus b(3.5f); V h = hiss(1.7f, 2400, 600, 162, .6f); env(h, [](float t, float) { return ad(t, .04f, .40f); }); b.add(tail(h, .4f), 0, .20f); shot("pressure_equalise", b, HALL, -7, .60f); }   // 44.28 s
    { Bus b(5.5f); b.add(tail(creak(1.8f, 125, 23, 163)), 0, .90f); b.add(tail(clunk(88, .6f, .4f, 164, 1.6f)), 1.6f, .16f); shot("hatch_swing", b, HALL, -5, .60f); }   // 44.35 s

    // ---- greenhouse
    { const float d[4] = {.60f, .32f, .70f, .55f}, a[4] = {330, 610, 520, 400}, e[4] = {520, 560, 330, 430}; const uint32_t s[4] = {180, 181, 182, 183}; for (int i = 0; i < 4; i++) { Bus b(2); b.add(servo(d[i], a[i], e[i], s[i]), 0, .12f); shot(num("robot_servo", i), b, GARDEN, -10, .45f, 13); } }   // 47.5 to 51.4 s
    { Bus b(1.2f); b.add(beep(1480, .06f), 0, .018f); b.add(beep(1975, .08f), .1f, .018f); shot("robot_chirp", b, GARDEN, -10, .25f); }   // 49 s
    { const float f[6] = {690, 1480, 910, 1890, 1160, 2080}; for (int i = 0; i < 6; i++) { Bus b(1.6f); b.add(tail(drip(f[i], 400 + i)), 0, .085f); if (i == 2 || i == 5) b.add(tail(drip(f[i] * 1.32f, 500 + i)), .06f + .015f * i, .05f); shot(num("drip", i), b, GARDEN, -11.8f, .25f, 14); } }   // 45.3 s

    // ---- suit lamp and tablet
    { Bus b(.8f); b.add(click(350, 2200), 0, .10f); shot("lamp_click", b, ROOM, -9, .35f); }   // 11.3 s
    { Bus b(1.8f); V s = noise(.72f, 650); Bq a = BP(760, .7f), c = BP(2300, .9f); for (auto& x : s) x = a(x) + .45f * c(x); env(s, [](float t, float u) { return (win(u, .22f, .5f) + .5f * win(clampf((u - .55f) / .4f, 0, 1), .3f, .5f)) * (.6f + .5f * gnoise(v3(t * 19, 8, .37f))); });   // sleeve cloth, then the hands settle
      b.add(s, 0, .20f); b.add(tail(thud(150, .025f, 651)), .56f, .07f); shot("tablet_raise", b, UI, -10, .40f); }
    { Bus b(1); b.add(click(270, 1500, 1.4f), 0, .42f); b.add(tail(thud(140, .03f, 271)), 0, .16f); shot("tablet_key", b, UI, -6, .55f); }   // 64.42 s
    { Bus b(1.2f); b.add(beep(784, .10f), 0, .070f); b.add(beep(1175, .20f), .12f, .070f); shot("tablet_confirm", b, UI, -8, .40f); }   // 64.5 s
    { Bus b(1.2f); b.add(beep(1318, .08f), 0, .055f); b.add(beep(1760, .26f), .11f, .055f); shot("tablet_tow_ack", b, UI, -8, .35f); }   // 66.1 s
    { Bus b(1); b.add(beep(1046, .05f), 0, .05f); shot("tablet_tick", b, UI, -12, .22f); }   // 62.12 s
    { Bus b(2.6f); auto tone = [&](float f, float d, float t, float g) { V v = beep(f, d, .03f); mix(v, beep(f * .5f, d, .03f), .5f); b.add(v, t, g); }; tone(330, .30f, 0, .07f); tone(220, .95f, .36f, .08f); shot("deorbit_armed", b, UI, -5, .55f); }   // two falling low tones with their octave below

    // ---- cupola and the ending
    { const float f[4] = {1380, 820, 1130, 960}; for (int i = 0; i < 4; i++) { Bus b(1.8f); b.add(tail(clunk(f[i], .5f, .10f, 190 + i, .5f)), 0, .030f); shot(num("hull_tick", i), b, GARDEN, -10, .18f, 15); } }   // 53 s
    { Bus b(1.2f); V a = noise(.66f, 290), c = noise(.5f, 292); run(a, LP(130)); env(a, [](float, float u) { return win(u, .05f, .35f); }); run(c, BP(280, .7f)); env(c, [](float, float u) { return win(u, .06f, .6f); }); b.add(a, 0, 1.1f); b.add(c, 0, .07f); b.add(tail(thud(48, .06f, 300)), 0, .30f); shot("thruster_distant", b, HELMET, -7, .55f); }   // 68 s
    { Bus b(5.6f); b.add(servo(4.2f, 52, 66, 290), 0, .060f); b.add(tail(creak(2.6f, 74, 11, 291)), .55f, .25f); b.add(tail(clunk(120, .7f, .30f, 292)), 4.1f, .06f); shot("mirror_drive", b, HELMET, -7, .35f); }   // 68.45 s

    // ---- level and write
    std::map<int, float> top; for (auto& c : clips) if (!c.loop && c.group) { scale(c.l, 1.f / burstRms(c.l)); top[c.group] = std::max(top[c.group], peakOf(c.l)); }
    FILE* m = fopen((out + "/manifest.tsv").c_str(), "w"); if (!m) { printf("ERROR cannot write to %s\n", out.c_str()); return 1; }
    fprintf(m, "name\tchannels\tloop\tperiod_samples\tpad_samples\tgain\tfilm_gain\n");
    for (auto& c : clips) {
        if (!c.loop) scale(c.l, powf(10.f, c.target / 20) / (c.group ? top[c.group] : peakOf(c.l)));
        // film_gain: the gain that would give this clip the level it has in the film (0: not in the film at this scale)
        float now = c.loop ? c.target : db(peakOf(c.l)), fg = c.loop ? (c.filmLevel == 0 ? 0 : powf(10.f, (c.filmLevel - now) / 20)) : c.filmLevel / peakOf(c.l);
        writeWav(out + "/" + c.name + ".wav", c); fprintf(m, "%s\t%d\t%d\t%d\t%d\t%.2f\t%.3f\n", c.name.c_str(), c.stereo ? 2 : 1, (int)c.loop, c.loop ? (int)c.l.size() : 0, c.loop ? PAD : 0, c.gain, fg);
    }
    fclose(m); printf("%zu clips written to %s\n", clips.size(), out.c_str()); return 0;
}
