// Prueft den Klangkern ohne Plugin: Stimmung, Physik, Stabilitaet, Sample-Analyse, Rechenzeit
#include "../Source/Klang.h"
#include "../Source/Analyse.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#if defined(__SSE__) || defined(_M_X64)
#include <xmmintrin.h>
#endif
using namespace scope;
static int fehler = 0;
#define PRUEF(c, ...) do { const bool ok_ = (c); std::printf("%s ", ok_ ? "ok    " : "FEHLER"); std::printf(__VA_ARGS__); std::printf("\n"); if (!ok_) ++fehler; } while (0)
struct Ton { std::vector<float> l, r; };
static Ton spiele(Synth& s, std::vector<int> noten, float an, float gesamt, float vel = .8f) {
    Ton t; const int n = int(gesamt * s.fs), aus = int(an * s.fs), B = 64; t.l.resize(size_t(n)); t.r.resize(size_t(n));
    s.takten(); for (int x : noten) s.tasteAn(x, vel); bool los = false;
    for (int i = 0; i < n; i += B) { if (!los && i >= aus) { for (int x : noten) s.tasteAb(x); los = true; } s.rechne(&t.l[size_t(i)], &t.r[size_t(i)], nullptr, std::min(B, n - i)); }
    return t;
}
static float spitze(const std::vector<float>& x) { float m = 0; for (float v : x) { if (!std::isfinite(v)) return 1e9f; m = std::max(m, std::abs(v)); } return m; }
static float rms(const std::vector<float>& x, float a, float b, float fs) { double e = 0; int n = 0; for (int i = int(a * fs); i < int(b * fs) && i < int(x.size()); ++i, ++n) e += double(x[size_t(i)]) * x[size_t(i)]; return float(std::sqrt(e / std::max(1, n))); }
static std::vector<std::complex<float>> spek(const std::vector<float>& x, float ab, float fs, size_t F = 65536) { std::vector<std::complex<float>> X(F); for (size_t i = 0; i < F; ++i) { const size_t j = size_t(ab * fs) + i; X[i] = j < x.size() ? x[j] * (.5f - .5f * std::cos(2 * kPi * float(i) / float(F))) : 0.f; } fft(X); return X; }
static float linie(const std::vector<float>& x, float ab, float fs, float von, float bis) { // staerkste Linie, parabolisch verfeinert
    const size_t F = 65536; auto X = spek(x, ab, fs, F); size_t k = 0; float m = 0; for (size_t i = size_t(von / fs * F); i < size_t(bis / fs * F); ++i) if (std::norm(X[i]) > m) { m = std::norm(X[i]); k = i; }
    if (k < 1) return 0; const float a = std::log(std::abs(X[k - 1]) + 1e-20f), b = std::log(std::abs(X[k]) + 1e-20f), c = std::log(std::abs(X[k + 1]) + 1e-20f); return (float(k) + .5f * (a - c) / (a - 2 * b + c)) * fs / float(F);
}
static float cent(float f, float z) { return 1200 * std::log2(std::max(1e-3f, f) / z); }
static void wav(const char* n, const Ton& t, float fs) { FILE* f = std::fopen(n, "wb"); if (!f) return; const uint32_t d = uint32_t(t.l.size() * 4), sr = uint32_t(fs), br = sr * 4, x = 36 + d, s16 = 16; const uint16_t e = 1, c = 2, ba = 4, bi = 16; std::fwrite("RIFF", 1, 4, f); std::fwrite(&x, 4, 1, f); std::fwrite("WAVEfmt ", 1, 8, f); std::fwrite(&s16, 4, 1, f); std::fwrite(&e, 2, 1, f); std::fwrite(&c, 2, 1, f); std::fwrite(&sr, 4, 1, f); std::fwrite(&br, 4, 1, f); std::fwrite(&ba, 2, 1, f); std::fwrite(&bi, 2, 1, f); std::fwrite("data", 1, 4, f); std::fwrite(&d, 4, 1, f); for (size_t i = 0; i < t.l.size(); ++i) for (float v : {t.l[i], t.r[i]}) { const int16_t q = int16_t(klemm(v, -1.f, 1.f) * 32767); std::fwrite(&q, 2, 1, f); } std::fclose(f); }
static Werte grund(int e) {
    Werte w; w.engine = e; w.rel = .3f;
    const float r[7][6] = {{.6f, .3f, 0, .2f, 0, 0}, {.9f, 0, 0, 0, 0, .3f}, {0, 0, 0, 0, 0, .3f}, {.17f, 0, 0, 0, 0, 0}, {.5f, 0, .5f, 0, 0, 0}, {.5f, 0, 0, 0, 0, 0}, {.1f, 0, 0, .3f, 0, .3f}};
    std::memcpy(w.r, r, sizeof r); return w;
}
int main(int argc, char** argv) {
#if defined(__SSE__) || defined(_M_X64)
    _mm_setcsr(_mm_getcsr() | 0x8040);
#endif
    const std::string wavs = argc > 1 ? argv[1] : "";
    auto S = [](float fs = 48000) { auto s = std::make_unique<Synth>(); s->bereit(fs); return s; };
    const char* namen[] = {"Zeitkristall", "Gedaechtnis", "Objekt", "Geometrie", "Stimme", "Saite", "Gitarre"};
    std::printf("-- Stimmung\n");
    for (float fs : {44100.f, 48000.f, 96000.f}) for (int e = 0; e < 7; ++e) {
        float mx = 0; for (int nt : {33, 45, 57, 69, 81}) { auto s = S(fs); s->roh = grund(e); s->roh.abkling = .75f; const auto t = spiele(*s, {nt}, 2.5f, 2.6f); const float z = 440 * std::pow(2.f, float(nt - 69) / 12.f); const float c = cent(linie(t.l, .6f, fs, z * .94f, z * 1.06f), z); mx = std::max(mx, std::abs(c)); }
        PRUEF(mx < (e == 4 ? 9.f : 4.f), "%s bei %.0f Hz: groesste Abweichung %.2f Cent", namen[e], double(fs), double(mx));
    }
    std::printf("-- Zeitkristall\n");
    { // Aus reinem Keimrauschen (kein Anschlag) muss ein Ton bei der halben Taktfrequenz wachsen
        auto s = S(); s->roh = grund(0); s->roh.schlag = 0; auto t = spiele(*s, {57}, 2.f, 2.1f); const float f = linie(t.l, .5f, 48000, 30, 5000);
        PRUEF(rms(t.l, 1.f, 1.8f, 48000) > .02f && std::abs(cent(f, 220)) < 5, "waechst aus Rauschen: RMS %.3f, Linie %.2f Hz bei Takt 440 Hz", double(rms(t.l, 1.f, 1.8f, 48000)), double(f));
        auto s2 = S(); s2->roh = grund(0); s2->roh.schlag = 0; s2->roh.r[0][0] = 0; auto t2 = spiele(*s2, {57}, 2.f, 2.1f);
        PRUEF(rms(t2.l, 1.f, 1.8f, 48000) < .002f, "ohne Modulation bleibt es still: RMS %.6f", double(rms(t2.l, 1.f, 1.8f, 48000)));
        auto obert = [&](float puls) { auto q = S(); q->roh = grund(0); q->roh.r[0][1] = puls; q->roh.r[0][3] = 0; auto x = spiele(*q, {45}, 2.f, 2.1f); auto X = spek(x.l, .6f, 48000); double tief = 0, hoch = 0; for (size_t i = 100; i < 30000; ++i) (float(i) * 48000 / 65536 < 260 ? tief : hoch) += std::norm(X[i]); return 10 * std::log10(hoch / tief); };
        const double a = obert(0), b = obert(.8f); PRUEF(b > a + 3, "schmaler Puls oeffnet hoehere Luecken: Obertonanteil %.1f -> %.1f dB", a, b);
    }
    { float mx = 0; for (float puls : {0.f, .05f, .12f, .2f, .5f, 1.f}) for (int nt : {40, 64}) { auto s = S(); s->roh = grund(0); s->roh.r[0][1] = puls; s->roh.r[0][0] = .75f; const float z = 440 * std::pow(2.f, float(nt - 69) / 12.f); mx = std::max(mx, std::abs(cent(linie(spiele(*s, {nt}, 2.f, 2.1f).l, .5f, 48000, 40, z * 1.4f), z))); } PRUEF(mx < 6, "Grundton stimmt bei jeder Pulsform: %.1f Cent", double(mx)); }
    std::printf("-- Gedaechtnis\n");
    { float mx = 0; for (int nt : {45, 57, 69}) { auto s = S(); s->roh = grund(1); s->roh.schlag = 0; s->roh.strich = .6f; s->roh.abkling = .6f; const float z = 440 * std::pow(2.f, float(nt - 69) / 12.f); mx = std::max(mx, std::abs(cent(linie(spiele(*s, {nt}, 2.5f, 2.6f).l, 1.f, 48000, 40, 6000), z))); } PRUEF(mx < 15, "gestrichene Kette trifft den Grundton: %.1f Cent", double(mx)); }
    {
        auto s = S(); s->roh = grund(1); s->roh.r[1][0] = .1f; s->roh.r[1][1] = .8f; s->roh.schlag = 1; auto t1 = spiele(*s, {45}, .5f, .8f, 1);
        auto summe = [&] { double d = 0; for (auto& z : s->material.zelle) d += z.load(); return d; }; const double d1 = summe(); for (int i = 0; i < 12; ++i) spiele(*s, {45}, .4f, .5f, 1); const double d2 = summe();
        PRUEF(d1 > 0 && d2 > d1 * 1.5, "Verschleiss waechst mit dem Spiel: %.2f -> %.2f", d1, d2);
        { auto v = S(); v->roh = grund(1); v->material.altern(1911, .55f); float mx = 0; for (int nt : {45, 52, 57, 64}) { const float zz = 440 * std::pow(2.f, float(nt - 69) / 12.f); mx = std::max(mx, std::abs(cent(linie(spiele(*v, {nt}, 1.6f, 1.7f).l, .2f, 48000, zz * .8f, zz * 1.25f), zz))); } PRUEF(mx < 45, "vernarbtes Material haelt die Stimmung: %.1f Cent", double(mx)); }
        s->roh.r[1][0] = 1; auto t2 = spiele(*s, {45}, .5f, .8f, 1); auto fr = S(); fr->roh = s->roh; auto t3 = spiele(*fr, {45}, .5f, .8f, 1); double df = 0, en = 0; for (size_t i = 0; i < t2.l.size(); ++i) { df += std::pow(t2.l[i] - t3.l[i], 2); en += std::pow(t3.l[i], 2); }
        PRUEF(df / en > .05, "gealtert klingt anders als neu: Unterschied %.0f %%", 100 * std::sqrt(df / en));
        s->roh.frost = true; s->roh.r[1][0] = .1f; const double d3 = summe(); spiele(*s, {45}, .4f, .5f, 1); PRUEF(std::abs(summe() - d3) < 1e-6, "Einfrieren haelt das Material fest");
        s->roh.frost = false; s->roh.r[1][1] = 0; s->roh.r[1][2] = 1; spiele(*s, {45}, .1f, 4.f, .1f); PRUEF(summe() < .3 * d3, "Heilung: %.2f -> %.2f", d3, summe());
    }
    std::printf("-- Objekt\n");
    { // bekannter Koerper -> Aufnahme -> Analyse
        const int n = 6; const float f[] = {311, 742.3f, 749.1f, 1530, 2891, 5210}, sg[] = {1.5f, 3, 3.6f, 6, 14, 40}, a[] = {1, .7f, .4f, .5f, .35f, .3f}; std::vector<float> x(96000); Zufall z;
        for (size_t i = 0; i < x.size(); ++i) { double y = 0; if (i > 2000) { const double t = double(i - 2000) / 48000; for (int k = 0; k < n; ++k) y += a[k] * std::exp(-sg[k] * t) * std::cos(2 * 3.14159265358979 * f[k] * t + k); } x[i] = float(.2 * y) + 1e-4f * z.bi(); }
        auto o = std::make_unique<ObjektModell>(); const auto t0 = std::chrono::steady_clock::now(); const bool gut = analysiere(x.data(), int(x.size()), 48000, *o); const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        int treffer = 0; for (int k = 0; k < n; ++k) for (int i = 0; i < o->n; ++i) if (std::abs(o->f[i] - f[k]) < 1.5f && std::abs(std::log(o->sigma[i] / sg[k])) < .35f && o->amp[i] > .5f * a[k]) { ++treffer; break; }
        PRUEF(gut && treffer == n, "Analyse findet %d von %d Moden (%d gesamt, %.0f ms)", treffer, n, o->n, ms); PRUEF(std::abs(o->grund - 311) < 1, "Grundton %.1f Hz", double(o->grund));
        if (treffer != n) for (int i = 0; i < o->n; ++i) std::printf("       %8.2f Hz  sigma %6.2f  amp %.3f\n", double(o->f[i]), double(o->sigma[i]), double(o->amp[i]));
        std::vector<float> still(48000, 0.f); PRUEF(!analysiere(still.data(), 48000, 48000, *o), "Stille wird abgelehnt");
        std::vector<float> ra(200000); for (auto& v : ra) v = z.bi(); analysiere(ra.data(), int(ra.size()), 48000, *o); bool fin = true; for (int i = 0; i < o->n; ++i) fin &= std::isfinite(o->f[i] + o->sigma[i] + o->amp[i]); PRUEF(fin, "Rauschen: %d Moden, alles endlich", o->n);
    }
    std::printf("-- Geometrie\n");
    { // 1D = Saite mit harmonischen Teiltoenen, 2D = Trommel (2. Mode 1.593)
        auto q = [&](float dim) { auto s = S(); s->roh = grund(3); s->roh.r[3][0] = (dim - 1) / 6; s->roh.ort = .5f; s->roh.abkling = .8f; return spiele(*s, {57}, 2.f, 2.1f).l; };
        const auto a = q(1), b = q(2); const float f1 = linie(a, .3f, 48000, 350, 500) / 220, f2 = linie(b, .3f, 48000, 330, 370) / 220;
        PRUEF(std::abs(f1 - 2) < .01f, "1D: 2. Teilton %.3f (Saite 2.000)", double(f1)); PRUEF(std::abs(f2 - 1.5933f) < .01f, "2D: 2. Teilton %.4f (Trommel 1.5933)", double(f2));
    }
    { // Verhaeltnis Ausklang zu Anfang darf mit Spannung kaum groesser sein als ohne
      float mx = 0; for (int o = 0; o < 5; ++o) for (int e = 2; e < 4; ++e) { float v[2]; for (int k = 0; k < 2; ++k) { auto s = S(); s->roh = grund(e); s->roh.objA = o; s->roh.r[e][4] = float(k); s->roh.schlag = 1; auto t = spiele(*s, {40, 52}, 3.f, 3.1f, 1); v[k] = rms(t.l, 2.4f, 3.f, 48000) / rms(t.l, .02f, .4f, 48000); } if (argc > 2) std::printf("       %d %d: %.4f %.4f\n", o, e, double(v[0]), double(v[1])); mx = std::max(mx, (v[1] + 1e-3f) / (v[0] + 1e-3f)); }
      PRUEF(mx < 1.6f, "volle Spannung pumpt keine Energie ein: Verhaeltnis %.2f", double(mx)); }
    std::printf("-- Stimme\n");
    { const auto& T = scope::mund::tabelle(); const float soll[5][2] = {{274, 860}, {355, 800}, {679, 1165}, {345, 1988}, {253, 2130}}; float mx = 0; for (int v = 0; v < 5; ++v) for (int m = 0; m < 2; ++m) mx = std::max(mx, std::abs(T.hol(float(v) / 4, m) / soll[v][m] - 1)); PRUEF(mx < .01f, "Rohrmodell trifft die Vokalformanten auf %.2f %%", double(mx * 100));
      // Formanten im Klang nachweisen: Fluestern hat keine Teiltoene, die staerkste Stelle ist der Formant
      for (int v : {0, 2, 4}) for (float gr : {0.f, .5f}) { auto s = S(); s->roh = grund(4); s->roh.schlag = 0; s->roh.r[4][0] = float(v) / 4; s->roh.r[4][3] = 1; s->roh.r[4][1] = gr; auto t = spiele(*s, {36}, 4.f, 4.1f); auto X = spek(t.l, .5f, 48000, 131072); const float sk = 1 / scope::mund::groesse(gr), f1 = soll[v][0] * sk; double bm = 0; float bf = 0; for (float f = f1 * .6f; f < f1 * 1.6f; f += 4) { double e = 0; for (int i = int((f - 25) / 48000 * 131072); i < int((f + 25) / 48000 * 131072); ++i) e += std::norm(X[size_t(i)]); if (e > bm) { bm = e; bf = f; } } PRUEF(std::abs(bf / f1 - 1) < .13f, "%s bei Groesse %.1f: Formant %.0f Hz, erwartet %.0f", v == 0 ? "U" : v == 2 ? "A" : "I", double(scope::mund::groesse(gr)), double(bf), double(f1)); }
      float lo = 1e9f, hi = 0; for (int nt : {40, 57, 72, 84}) for (int v = 0; v < 5; ++v) { auto s = S(); s->roh = grund(4); s->roh.r[4][0] = float(v) / 4; const float q = rms(spiele(*s, {nt}, 1.f, 1.1f).l, .3f, .9f, 48000); lo = std::min(lo, q); hi = std::max(hi, q); } PRUEF(hi / lo < 2.6f, "Lautheit gleich ueber Vokale und Lagen: Faktor %.2f", double(hi / lo)); }
    std::printf("-- Saite\n");
    { auto s = S(); s->roh = grund(5); s->roh.abkling = .45f; auto t = spiele(*s, {57}, 4.f, 4.1f); auto q = S(); q->roh = s->roh; q->roh.r[5][1] = .8f; auto t2 = spiele(*q, {57}, 4.f, 4.1f); const float a = rms(t.l, 3.f, 3.9f, 48000), b = rms(t2.l, 3.f, 3.9f, 48000), f = linie(t2.l, 2.5f, 48000, 40, 6000);
      PRUEF(b > .02f && b > 20 * a, "Leben haelt den Ton: %.5f -> %.4f", double(a), double(b)); PRUEF(std::abs(cent(f, 220)) < 8 || std::abs(cent(f, 440)) < 8 || std::abs(cent(f, 660)) < 8, "lebende Saite bleibt gestimmt: %.1f Hz", double(f));
      for (float m : {0.f, .5f, 1.f}) { float mx = 0; for (int nt : {33, 57, 81}) { auto v = S(); v->roh = grund(5); v->roh.r[5][0] = m; v->roh.abkling = .7f; const float zz = 440 * std::pow(2.f, float(nt - 69) / 12.f); mx = std::max(mx, std::abs(cent(linie(spiele(*v, {nt}, 1.7f, 1.8f).l, .15f, 48000, zz * .8f, zz * 1.3f), zz))); } PRUEF(mx < 5, "Material %.1f: %.2f Cent", double(m), double(mx)); }
      auto v = S(); v->roh = grund(5); v->roh.schlag = 0; v->roh.strich = .6f; const float fb = linie(spiele(*v, {57}, 2.f, 2.1f).l, .5f, 48000, 40, 6000); PRUEF(std::abs(cent(fb, 220)) < 15, "gestrichen: %.1f Hz", double(fb)); }
    std::printf("-- Gitarre\n");
    { const char* mn[] = {"Nylon", "Western", "Jazz", "Single Coil", "Humbucker"};
      for (int m = 0; m < kGitarren; ++m) { float mx = 0; for (int nt : {40, 48, 57, 64, 76}) { auto s = S(); s->roh = grund(6); s->roh.modell = m; const float zz = 440 * std::pow(2.f, float(nt - 69) / 12.f); mx = std::max(mx, std::abs(cent(linie(spiele(*s, {nt}, 2.2f, 2.3f).l, .5f, 48000, zz * .95f, zz * 1.05f), zz))); } PRUEF(mx < 4, "%s gestimmt: %.2f Cent", mn[m], double(mx)); }
      { auto s = S(); s->roh = grund(6); s->roh.modell = 3; s->roh.ort = .1f; s->roh.haerte = 1; s->roh.r[6][0] = 0; s->roh.abkling = .8f; const auto t = spiele(*s, {40}, 3.f, 3.1f); const float f1 = linie(t.l, .6f, 48000, 78, 87); const int nn = 14; const float soll14 = f1 * nn * std::sqrt((1 + 1.1e-4f * nn * nn) / (1 + 1.1e-4f)), f14 = linie(t.l, .6f, 48000, soll14 * .985f, soll14 * 1.02f); PRUEF(std::abs(cent(f14, soll14)) < 6, "Steifigkeit der E-Saite: 14. Teilton %.1f Hz, gemessene Saite %.1f Hz (ohne Steifigkeit %.1f)", double(f14), double(soll14), double(f1 * nn)); }
      { auto s = S(); s->roh = grund(6); s->roh.modell = 1; const auto t = spiele(*s, {52}, 5.f, 5.1f); const float a = 20 * std::log10(rms(t.l, .1f, .3f, 48000) / rms(t.l, .6f, .8f, 48000)) * 2, b = 20 * std::log10(rms(t.l, 3.f, 3.3f, 48000) / rms(t.l, 4.f, 4.3f, 48000)); PRUEF(a > 1.25f * b && b > .5f, "doppelter Ausklang: erst %.1f, spaeter %.1f dB/s", double(a), double(b)); }
      { auto s = S(); s->roh = grund(6); s->takten(); for (int nt : {40, 47, 52, 56, 59, 64}) s->an(nt, .8f); int maske = 0; for (auto& v : s->st) if (v.aktiv() && v.gehalten) maske |= 1 << v.saitenNr; PRUEF(maske == 63, "E-Dur verteilt sich auf sechs Saiten (%d)", maske); }
      { auto kl = [&](float v) { auto s = S(); s->roh = grund(6); s->roh.modell = 4; s->roh.r[6][4] = v; s->roh.r[6][5] = 0; auto t = spiele(*s, {69}, 2.f, 2.1f); auto X = spek(t.l, .4f, 48000); double h = 0, g = 0; for (size_t i = 100; i < 32000; ++i) { const float f = float(i) * 48000 / 65536, q = f / 440; const double e = std::norm(X[i]); (std::abs(q - std::round(q)) * 440 < 9 + .006f * f ? h : g) += e; } return float(10 * std::log10(g / h)); }; const float n = kl(.9f); PRUEF(n < -40, "High Gain ohne schiefe Nebentoene: %.0f dB", double(n)); }
      { float lo = 1e9f, hi = 0; for (float v : {0.f, .15f, .3f, .5f, .7f, 1.f}) { auto s = S(); s->roh = grund(6); s->roh.modell = 3; s->roh.r[6][4] = v; const float q = rms(spiele(*s, {40, 47, 52}, 1.5f, 1.6f).l, .05f, 1.f, 48000); lo = std::min(lo, q); hi = std::max(hi, q); } PRUEF(hi / lo < 2.4f, "Verstaerkerregler bleibt gleich laut: Faktor %.2f", double(hi / lo)); }
      { auto s = S(); s->roh = grund(6); s->takten(); std::vector<float> L(24000), R(24000); s->an(45, .8f); s->rechne(L.data(), R.data(), nullptr, 24000); auto& v = s->st[0]; float gl = 0, vor = 0; auto teil = [&](float& mx) { float a[32]{}, b[32]{}; v.rechne(a, b, nullptr, 32, 0); static float alt = 0; for (float x : b) { mx = std::max(mx, std::abs(x - alt)); alt = x; } }; float weg = 0; teil(weg); for (int i = 0; i < 100; ++i) teil(vor); v.hitAmp = 0; v.brems = 0; for (int i = 0; i < 100; ++i) teil(gl); PRUEF(gl < 1.5f * vor, "Neuanschlag schneidet die Saite ohne Knacks ab: groesster Sprung %.4f statt %.4f", double(gl), double(vor)); }
      { float p[2]; for (int k = 0; k < 2; ++k) { auto s = S(); s->roh = grund(6); s->roh.modell = 4; s->roh.r[6][4] = k ? .85f : .1f; auto t = spiele(*s, {40, 47, 52}, 2.f, 2.1f); auto X = spek(t.l, .2f, 48000); double g = 0, h = 0; for (size_t i = 60; i < 30000; ++i) { const float f = float(i) * 48000 / 65536; (f > 800 ? h : g) += std::norm(X[i]); } p[k] = float(10 * std::log10(h / g)); } PRUEF(p[1] > p[0] + 3, "Verstaerker zerrt: Obertoene %.1f -> %.1f dB", double(p[0]), double(p[1])); }
      { auto s = S(); s->roh = grund(6); s->roh.stimmen = 1; std::vector<float> L(96000), R(96000); s->takten(); s->an(57, .8f); s->rechne(L.data(), R.data(), nullptr, 48000); s->an(59, .8f); int n = 0; bool h = false; for (auto& v : s->st) if (v.aktiv() && v.gehalten) { ++n; h = v.hammer; } PRUEF(n == 1 && h, "einstimmig gebunden: Hammer-on ohne neuen Anschlag"); } }
    std::printf("-- Strumming\n");
    { struct G { const char* n; std::vector<int> t; int b[6]; }; const G gr[] = {{"C", {48, 52, 55}, {-1, 3, 2, 0, 1, 0}}, {"G", {43, 47, 50}, {3, 2, 0, 0, 0, 3}}, {"Em", {40, 43, 47}, {0, 2, 2, 0, 0, 0}}, {"Am", {45, 48, 52}, {-1, 0, 2, 2, 1, 0}}, {"F", {41, 45, 48}, {1, 3, 3, 2, 1, 1}}, {"D", {50, 54, 57}, {-1, -1, 0, 2, 3, 2}}, {"E", {40, 44, 47}, {0, 2, 2, 1, 0, 0}}};
      for (auto& x : gr) { int b[6]; const bool ok = gitarrenGriff(x.t.data(), int(x.t.size()), b); bool gl = ok; for (int i = 0; i < 6; ++i) gl &= b[i] == x.b[i]; PRUEF(gl, "Griff %-2s: %d %d %d %d %d %d", x.n, b[0], b[1], b[2], b[3], b[4], b[5]); }
      int schlecht = 0; for (int w = 36; w < 72; ++w) for (auto iv : {std::vector<int>{0, 4, 7}, {0, 3, 7}, {0, 4, 7, 10}, {0, 3, 7, 10}, {0, 4, 7, 11}, {0, 5, 7}, {0, 3, 6}}) { for (int& i : iv) i += w; int b[6]; if (!gitarrenGriff(iv.data(), int(iv.size()), b)) { ++schlecht; continue; } int m = 0, soll = 0, erst = -1; for (int i : iv) soll |= 1 << (i % 12); for (int s = 0; s < 6; ++s) if (b[s] >= 0) { m |= 1 << ((stimmung[s] + b[s]) % 12); if (erst < 0) erst = stimmung[s] + b[s]; } if (m != soll || erst % 12 != w % 12) ++schlecht; }
      PRUEF(schlecht == 0, "252 Akkorde: alle Toene da, Basston stimmt (%d Fehler)", schlecht);
      const auto spiel = [&](int art, std::vector<int> t, float dauer) { auto s = S(); s->roh = grund(5); s->roh.strum = art; s->roh.strumZeit = .6f; s->takten(); for (int n : t) s->tasteAn(n, .8f); std::vector<std::pair<int, int>> e; uint32_t alt = 0; float L[32], R[32]; for (int k = 0; k < int(dauer * 48000 / 32); ++k) { s->rechne(L, R, nullptr, 32); for (auto& v : s->st) if (v.aktiv() && v.alter > alt) { e.push_back({k * 32, v.note}); } alt = s->zeit; } for (int n : t) s->tasteAb(n); bool still = true; for (int k = 0; k < 15000; ++k) s->rechne(L, R, nullptr, 32); for (auto& v : s->st) still &= !v.aktiv(); if (!still) e.clear(); return e; };
      auto a = spiel(1, {48, 52, 55}, .8f); bool steigt = a.size() == 5; for (size_t i = 1; i < a.size(); ++i) steigt &= a[i].second > a[i - 1].second && a[i].first > a[i - 1].first; PRUEF(steigt, "Abschlag: %d Saiten nacheinander, %.0f ms", int(a.size()), a.empty() ? 0. : double(a.back().first - a[0].first) / 48);
      auto u = spiel(2, {48, 52, 55}, .8f); PRUEF(u.size() == 5 && u[0].second > u[4].second, "Aufschlag laeuft abwaerts");
      auto p = spiel(4, {48, 52, 55}, 1.99f); int bas = 0; std::vector<int> zt; for (auto& x : p) if (x.second == 48) { ++bas; zt.push_back(x.first); } bool takt_ = bas == 4; for (size_t i = 1; i < zt.size(); ++i) takt_ &= std::abs(zt[i] - zt[i - 1] - 24000) < 200; PRUEF(takt_, "Viertel bei 120 BPM: %d Schlaege, gleichmaessig", bas);
      auto e1 = spiel(1, {57}, .3f); PRUEF(e1.size() == 1 && e1[0].second == 57, "einzelne Note bleibt einzeln"); }
    std::printf("-- LFO\n");
    { auto s = S(); float mx = 0; for (int f = 0; f < kFormen; ++f) for (int i = 0; i < 1000; ++i) mx = std::max(mx, std::abs(lfoForm(f, float(i) / 1000, s->kurve[0].data()))); PRUEF(mx <= 1.15f, "alle %d Wellenformen im Rahmen, groesster Wert %.2f", kFormen, double(mx));
      int tot = 0; for (int e = 0; e < kEngines; ++e) for (int zi = 1; zi < kZiele; ++zi) { auto q = S(); q->roh.engine = e; auto& w = q->roh; for (auto& r : w.r) for (auto& x : r) x = .5f; w.rauschen = w.strich = w.extern_ = w.drive = w.delay = w.hall = w.reso = w.gleiten = w.schlag = w.haerte = w.cut = w.hell = .4f; w.s = .5f; w.a = w.d = w.rel = .4f; w.lfo[5].form = 3; w.lfo[5].tiefe2 = .5f; w.lfo[5].ziel2 = 0; q->takten(false); q->takten(false); Werte ohne = q->w; const float t0 = q->tonPlus, l0 = q->lautPlus; w.lfo[5].ziel2 = zi; q->takten(false); bool anders = q->tonPlus != t0 || q->lautPlus != l0 || (zi >= 35 && q->lfoPlus[zi - 35] != 0); for (int i = 0; i < 6; ++i) anders |= q->w.r[e][i] != ohne.r[e][i]; for (int k = 7; k < 35; ++k) if (k != 10 && k != 11) anders |= q->w.*zielInfo(k).m != ohne.*zielInfo(k).m; if (!anders) { ++tot; std::printf("       Engine %d Ziel %d ohne Wirkung\n", e, zi); } }
      PRUEF(tot == 0, "alle %d Ziele wirken in allen Engines", kZiele - 1);
      auto q = S(); q->roh.lfo[2].sync = 6; q->roh.bpm = 120; int um = 0; float alt = 0; for (int i = 0; i < 48000 * 4 / kTakt; ++i) { q->takten(); if (q->lfoPhase[2] < alt) ++um; alt = q->lfoPhase[2]; } PRUEF(um == 7 || um == 8, "1/4 bei 120 BPM: %d Umlaeufe in 4 s", um); }
    std::printf("-- Charakter\n");
    { // "vertraut" muss Teiltoene auf ganzzahlige Verhaeltnisse ziehen
      for (int e : {2, 3}) { float an[2]; for (int k = 0; k < 2; ++k) { auto s = S(); s->roh = grund(e); s->roh.objA = 1; s->roh.ort = .35f; s->roh.abkling = .8f; s->roh.charakter = k ? -1.f : 0.f; auto t = spiele(*s, {57}, 2.f, 2.1f); auto X = spek(t.l, .2f, 48000); double h = 0, g = 0; for (size_t i = 200; i < 12000; ++i) { const float v = float(i) * 48000 / 65536 / 220, n = std::floor(v + .5f); const double q = std::norm(X[i]); g += q; if (n >= 1 && std::abs(v - n) < .03f) h += q; } an[k] = float(h / g); } PRUEF(an[1] > .97f && an[1] >= an[0], "%s: harmonischer Anteil %.2f -> %.2f", namen[e], double(an[0]), double(an[1])); } }
    std::printf("-- Stabilitaet: 400 Zufallsklaenge\n");
    { Zufall z; z.s = 4711; int schlecht = 0, still = 0; float mx = 0; auto s = S();
      for (int i = 0; i < 400; ++i) { if (i % 40 == 0) s = S(i % 80 ? 44100.f : 96000.f); Werte w; w.engine = i % 7; w.modell = int(z.uni() * 4.9f); w.extern_ = 0; w.strum = int(z.uni() * 12.9f); w.strumGriff = i & 1; w.strumZeit = z.uni(); for (auto& e : w.r) for (auto& v : e) v = z.uni(); for (int k : {0, 1, 2}) w.r[2][k] = z.bi(); w.r[3][1] = z.bi(); w.r[4][1] = z.bi(); w.r[5][4] = z.bi(); w.r[6][2] = z.bi(); w.r[0][5] = z.bi();
        w.schlag = z.uni(); w.haerte = z.uni(); w.rauschen = z.uni() * float(i & 1); w.strich = z.uni() * float((i >> 1) & 1); w.ort = z.uni(); w.abkling = z.uni(); w.hell = z.uni(); w.a = z.uni() * .3f; w.d = z.uni(); w.s = z.uni(); w.rel = z.uni() * .7f; w.cut = .3f + .7f * z.uni(); w.reso = z.uni(); w.filtHuelle = z.bi(); w.objA = int(z.uni() * 5.9f); w.objB = int(z.uni() * 5.9f);
        for (auto& l : w.lfo) { l.tempo = z.uni(); l.tiefe = z.bi(); l.ziel = int(z.uni() * 40.9f); l.ziel2 = int(z.uni() * 40.9f); l.tiefe2 = z.bi(); l.sync = int(z.uni() * 12.9f); l.neu = z.uni() > .5f; l.form = int(z.uni() * 14.9f); } w.drive = z.uni(); w.delay = z.uni(); w.delayFb = z.uni(); w.hall = z.uni(); w.hallGroesse = z.uni(); w.gleiten = z.uni() * float(i % 3 == 0); w.charakter = z.bi(); w.farbe = z.bi(); w.laenge = z.bi(); w.bewegung = z.uni(); w.raum = z.bi(); w.trim = z.bi(); w.stimmen = 1 + int(z.uni() * 15); w.laut = 1;
        s->roh = w; s->bend = z.bi(); if (i % 40 == 7) s->material.altern(uint32_t(i), 1.f);
        auto t = spiele(*s, {24 + int(z.uni() * 80), 24 + int(z.uni() * 100), 60}, .4f, .6f, z.uni()); const float p = std::max(spitze(t.l), spitze(t.r)); mx = std::max(mx, p < 100 ? p : 0); if (!(p <= 1.0f)) { ++schlecht; } if (p < 1e-5f) ++still; }
      { Zufall y; y.s = 99; for (int i = 0; i < 300; ++i) { auto q = S(i & 1 ? 44100.f : 48000.f); q->roh = grund(0); for (int k = 0; k < 4; ++k) q->roh.r[0][k] = y.uni(); q->roh.r[0][0] = .3f + .7f * y.uni(); q->roh.rauschen = y.uni(); q->roh.hell = y.uni(); q->roh.haerte = y.uni(); auto t = spiele(*q, {28 + int(70 * y.uni())}, .8f, .8f); if (rms(t.l, .4f, .8f, 44100) > .75f) ++schlecht; } }
      PRUEF(schlecht == 0, "kein Ausreisser, groesster Pegel %.3f, stumm: %d", double(mx), still); }
    std::printf("-- Rechenzeit (8 Stimmen, 48 kHz)\n");
    for (int e = 0; e < 7; ++e) { auto s = S(); s->roh = grund(e); s->roh.abkling = 1; s->roh.rauschen = .3f; s->roh.r[1][1] = .5f; s->roh.r[1][0] = .3f; const auto t0 = std::chrono::steady_clock::now(); spiele(*s, {36, 40, 43, 48, 52, 55, 60, 64}, 3.f, 3.f); const double sek = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); PRUEF(sek / 3 < .6, "%s: %.0f %% eines Kerns", namen[e], sek / 3 * 100); }
    std::printf("-- Pegel je Engine\n");
    for (int e = 0; e < 7; ++e) { auto s = S(); s->roh = grund(e); auto t = spiele(*s, {48, 55, 64}, 1.5f, 2.f); std::printf("       %s: Spitze %.3f RMS %.3f\n", namen[e], double(spitze(t.l)), double(rms(t.l, 0, 1.5f, 48000))); if (!wavs.empty()) wav((wavs + "/" + namen[e] + ".wav").c_str(), t, 48000); }
    std::printf(fehler ? "\n%d Fehler\n" : "\nAlles in Ordnung\n", fehler); return fehler ? 1 : 0;
}
