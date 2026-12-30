// Scope Synth - Gitarre: alles hinter den Saiten. Korpus, mitschwingende Leersaiten, Tonabnehmer, Verstaerker, Lautsprecher.
#pragma once
#include "Modell.h"
#include "Strum.h"
#include <complex>
#include <cstring>

namespace scope {
struct GitarrenModell {
    bool elektrisch;
    float t0, tH;            // Nachhall der tiefen E-Saite am Grundton und bei 3 kHz in s
    float B[kSaiten];        // Inharmonizitaet der Leersaiten
    float luft, decke;       // Korpus: Luft- und Deckenresonanz in Hz
    float direkt, neigung;   // Anteil der Hoehen am Korpus vorbei, Abfall der hohen Korpusmoden
    float ta, taf, taq;      // Tonabnehmer: Lage (Anteil der Saite), Resonanz mit Kabel in Hz, Guete
};
constexpr int kGitarren = 5;
// B: Stahl nach Zollner 2007, Nylon in der Groessenordnung von Jaervelaeinen u.a. und Roberts 2015.
// Korpus nach Messungen: Luft um 100 Hz, Decke 180 bis 223 Hz, Dipole 250 bis 450 Hz. Uebrige Werte plausibel gewaehlt, nicht nachgemessen.
inline const GitarrenModell gitarren[kGitarren] = {
    {false, 6.0f, .60f, {1.7e-5f, 2.4e-5f, 5.0e-5f, 1.1e-4f, 5.5e-5f, 2.5e-5f}, 98, 188, .30f, .45f, .16f, 3000, 1.f},   // Nylon
    {false, 11.f, 2.6f, {8.0e-5f, 5.5e-5f, 4.0e-5f, 5.0e-5f, 6.0e-5f, 2.2e-5f}, 104, 205, .80f, .12f, .16f, 4500, 1.f},  // Western
    {true, 8.0f, 1.1f, {1.3e-4f, 8.5e-5f, 6.0e-5f, 5.0e-5f, 5.5e-5f, 2.4e-5f}, 116, 219, .12f, .60f, .235f, 2100, .9f},  // Jazz, Hals
    {true, 14.f, 3.0f, {1.1e-4f, 6.5e-5f, 4.5e-5f, 8.4e-5f, 2.9e-5f, 1.1e-5f}, 116, 230, .20f, .50f, .150f, 4100, 2.6f}, // Single Coil
    {true, 15.f, 2.8f, {1.1e-4f, 6.5e-5f, 4.5e-5f, 8.4e-5f, 2.9e-5f, 1.1e-5f}, 116, 230, .20f, .50f, .095f, 2900, 1.7f}}; // Humbucker, Steg

struct Bq { float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    float operator()(float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void setz(float B0, float B1, float B2, float A0, float A1, float A2) { b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0; }
    void tief(float f, float q, float fs) { const float w = 2 * kPi * std::min(f, .47f * fs) / fs, c = std::cos(w), a = std::sin(w) / (2 * q); setz((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + a, -2 * c, 1 - a); }
    void hoch(float f, float q, float fs) { const float w = 2 * kPi * f / fs, c = std::cos(w), a = std::sin(w) / (2 * q); setz((1 + c) / 2, -1 - c, (1 + c) / 2, 1 + a, -2 * c, 1 - a); }
    void glocke(float f, float q, float db, float fs) { const float w = 2 * kPi * std::min(f, .45f * fs) / fs, c = std::cos(w), a = std::sin(w) / (2 * q), A = std::pow(10.f, db / 40); setz(1 + a * A, -2 * c, 1 - a * A, 1 + a / A, -2 * c, 1 - a / A); }
    void leer() { z1 = z2 = 0; } };

struct GitarrenKoerper {
    static constexpr int M = 48, kMit = 2048;
    float fs = 48000; int modell = -1; float groesse = 9;
    alignas(32) float a1[M]{}, a2[M]{}, b0[M]{}, y1[M]{}, y2[M]{}, gl[M]{}, gr[M]{}; float x1 = 0, x2 = 0, direkt = .2f, hpA = 0, hpK = .1f;
    float mit[kSaiten][kMit]{}; int mp = 0; float md[kSaiten]{}, mg[kSaiten]{}, mlp[kSaiten]{}; bool besetzt[kSaiten]{};
    Bq pu, pu2, vHoch, vMitte, zHoch, zTief, auf[3], ab[3], box[6]; float lx = 0, ruhe = 0; bool aktiv = false;
    float knarz = 0, knarzF = 2000, knarzAb = 0; Bq knarzFilt; Zufall z;

    void bereit(float f) { fs = f; modell = -1; loeschen(); const float o = 4 * fs; const float qs[3] = {.5177f, .7071f, 1.9319f}; for (int i = 0; i < 3; ++i) { auf[i].tief(.42f * fs, qs[i], o); ab[i].tief(.42f * fs, qs[i], o); }
        for (int s = 0; s < kSaiten; ++s) { const float fr = 440.f * std::pow(2.f, float(stimmung[s] - 69) / 12.f), w = 2 * kPi * fr / fs, a = .30f; md[s] = klemm(fs / fr - std::atan2(a * std::sin(w), 1 - a * std::cos(w)) / w, 3.f, float(kMit - 3)); mg[s] = std::pow(10.f, -3.f / (fr * 3.2f)); }
        hpK = 1 - std::exp(-2 * kPi * 1500.f / fs); }
    void loeschen() { std::memset(y1, 0, sizeof y1); std::memset(y2, 0, sizeof y2); std::memset(mit, 0, sizeof mit); std::memset(mlp, 0, sizeof mlp); x1 = x2 = hpA = lx = 0; for (Bq* q : {&pu, &pu2, &vHoch, &vMitte, &zHoch, &zTief, &auf[0], &auf[1], &auf[2], &ab[0], &ab[1], &ab[2], &knarzFilt}) q->leer(); for (auto& q : box) q.leer(); knarz = 0; }
    void stelle(int m, float gross) {
        if (m == modell && std::abs(gross - groesse) < .002f) return; modell = m; groesse = gross; const auto& g = gitarren[m]; const float sk = std::pow(2.f, -.7f * gross); Zufall r; r.s = 4321u + uint32_t(m) * 77u;
        const float f8[8] = {g.luft, g.decke, g.decke * 1.13f, 285, 390, 452, 548, 640}, q8[8] = {15, 19, 24, 26, 30, 32, 32, 34}, a8[8] = {1.0f, 1.25f, .55f, .5f, .48f, .38f, .36f, .33f};
        for (int i = 0; i < M; ++i) {
            float f, q, a, st; if (i < 8) { f = f8[i]; q = q8[i]; a = a8[i]; st = i < 3 ? 0.f : .5f * r.bi(); } else { const float t = float(i - 8) / float(M - 9); f = 730.f * std::pow(9.5f, t) * (1 + .05f * r.bi()); q = 30 - 12 * t; a = .36f * std::pow(f / 700.f, -g.neigung) * (.65f + .7f * r.uni()) * (r.uni() > .5f ? 1.f : -1.f); st = .85f * r.bi(); }
            f = std::min(f * sk, .45f * fs); const float R = std::exp(-kPi * f / (q * fs)); a1[i] = 2 * R * std::cos(2 * kPi * f / fs); a2[i] = -R * R; b0[i] = (1 - R * R) * .5f; gl[i] = a * (1 - st); gr[i] = a * (1 + st); }
        direkt = g.direkt; pu.tief(g.taf, g.taq, fs); pu2.tief(std::min(.45f * fs, g.taf * 2.6f), .6f, fs);
        vHoch.hoch(85, .7f, fs); vMitte.glocke(650, .7f, m == 3 ? -5.f : m == 2 ? 1.f : -1.f, fs); zHoch.hoch(25, .7f, 4 * fs); zTief.tief(7000, .7f, 4 * fs);
        box[0].hoch(78, .9f, fs); box[1].glocke(115 * sk, 1.4f, 4.5f, fs); box[2].glocke(420, 1.f, -3.5f, fs); box[3].glocke(m == 2 ? 1700.f : 2600.f, 1.1f, m == 2 ? 2.f : 5.f, fs); box[4].tief(m == 2 ? 3300.f : 4700.f, .9f, fs); box[5].tief(m == 2 ? 4200.f : 5400.f, .7f, fs);
    }
    void quietsche(float st, float f) { knarz = st; knarzF = f; knarzAb = std::exp(-1.f / (.045f * fs)); knarzFilt.hoch(f, 2.2f, fs); }
    static float roehre(float x) { return std::tanh(x + .28f) - .2729f; }    // leicht unsymmetrisch, .2729 = tanh(.28)

    void rechne(const float* steg, const float* tonab, float* L, float* R, int n, float mitschw, float verst) {
        const bool el = gitarren[modell].elektrisch; const float ampAnteil = el ? 1.f : std::min(1.f, verst * 4.f), mikro = el ? .10f * (1 - std::min(1.f, verst * 3)) : 2.6f * (1 - .8f * ampAnteil);
        const float g1 = .8f * std::pow(420.f, verst), nach = 1.f / (.6f + 4.3f * g1 / (g1 + 6.f)); double e = 0; const int K = kMit - 1;
        for (int t = 0; t < n; ++t) {
            float x = steg[t]; if (knarz > 1e-5f) { knarz *= knarzAb; x += knarzFilt(z.bi()) * knarz; }
            if (mitschw > .001f) { float s6 = 0; const float ein = x * .02f; for (int s = 0; s < kSaiten; ++s) { const int k = int(md[s]); const float f = md[s] - float(k); float y = mit[s][(mp - k) & K] * (1 - f) + mit[s][(mp - k - 1) & K] * f; mlp[s] += .7f * (y - mlp[s]); y = mlp[s] * (besetzt[s] ? .90f : mg[s]); s6 += y; mit[s][mp] = y + ein; } mp = (mp + 1) & K; x += s6 * mitschw * 1.6f; }
            float l = 0, r = 0;
            if (mikro > .001f) {
                const float d = x - x2; float al[8]{}, ar[8]{}; for (int i = 0; i < M; i += 8) for (int j = 0; j < 8; ++j) { const int k = i + j; const float y = b0[k] * d + a1[k] * y1[k] + a2[k] * y2[k]; y2[k] = y1[k]; y1[k] = y; al[j] += gl[k] * y; ar[j] += gr[k] * y; }
                x2 = x1; x1 = x; hpA += hpK * (x - hpA); const float h = (x - hpA) * direkt; for (int j = 0; j < 8; ++j) { l += al[j]; r += ar[j]; } l = (l + h) * mikro; r = (r + h) * mikro;
            }
            if (ampAnteil > .001f) {
                float y = vMitte(vHoch(pu2(pu(tonab[t])))) * g1, o = 0; for (int u = 0; u < 4; ++u) { float v = u == 0 ? 4 * y : 0.f; for (auto& q : auf) v = q(v); v = roehre(v); v = zTief(zHoch(v)); v = std::tanh(v * (1 + 1.6f * verst)); for (auto& q : ab) v = q(v); if (u == 3) o = v; }
                for (auto& q : box) o = q(o); o *= nach * ampAnteil * 1.5f; l += o; r += o;
            }
            L[t] += l; R[t] += r; e += double(l) * l + double(r) * r;
        }
        ruhe = float(e / n); if (!(ruhe < 1e6f)) { loeschen(); ruhe = 0; } aktiv = ruhe > 1e-10f;
    }
};
} // namespace scope
