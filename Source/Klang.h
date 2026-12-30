// Scope Synth - Klangkern: vier Engines, Stimmen, Effekte. Ohne JUCE, damit er allein testbar ist.
#pragma once
#include "GeometrieTabelle.h"
#include "Modell.h"
#include "StimmTabelle.h"
#include "Strum.h"
#include "Gitarre.h"
#include <complex>
#include <cstring>

namespace scope {

constexpr int kTakt = 32;        // Regler werden alle 32 Samples nachgefuehrt

// ---------------------------------------------------------------- Bild fuer die Oberflaeche
struct Bild { int engine = 0, n = 0; float q[kModen]{}, x[kModen]{}; float hub = 0, takt = 0, note = 0; };
struct BildPuffer {              // ein Schreiber, ein Leser
    static constexpr uint32_t N = 64;
    std::array<Bild, N> b; std::atomic<uint32_t> w{0}, r{0};
    Bild* neu() { const auto i = w.load(std::memory_order_relaxed); return i - r.load(std::memory_order_acquire) >= N ? nullptr : &b[i % N]; }
    void ab() { w.store(w.load(std::memory_order_relaxed) + 1, std::memory_order_release); }
    bool hole(Bild& z) { const auto i = r.load(std::memory_order_relaxed); if (i == w.load(std::memory_order_acquire)) return false; z = b[i % N]; r.store(i + 1, std::memory_order_release); return true; }
};

inline float expo(float x, float a, float b) { return a * std::pow(b / a, x); }

// ---------------------------------------------------------------- Umrechnung Regler -> Physik
namespace wert {
inline float t60(float x) { return expo(x, .08f, 40.f); }
inline float cutoff(float x) { return expo(x, 25.f, 20000.f); }
inline float risse(float x) { return x < .02f ? 0.f : expo((x - .02f) / .98f, .25f, 24.f); }
inline float streck(float x) { return .012f * std::pow(80.f, x); }
inline float dimension(float x) { return 1.f + 6.f * x; }
inline float kruemmung(float x) { return x < 0 ? 12.5f * x : 6.f * x; }
inline float rotation(float x) { return 24.f * x * x; }
inline float attack(float x) { return .001f + 6.f * x * x * x; }
inline float decay(float x) { return .01f + 10.f * x * x * x; }
inline float lfo(float x) { return expo(x, .03f, 25.f); }
inline float gleit(float x) { return x <= 0 ? 0.f : .01f + 2.f * x * x; }
inline float strumZeit(float x) { return expo(x, .008f, .45f); }  // Dauer eines ganzen Schlags in s
inline float delayTeil(int i) { constexpr float t[] = {.125f, .25f, 1 / 3.f, .375f, .5f, .75f, 1.f, 1.5f, 2.f}; return t[std::max(0, std::min(8, i))]; } // in Viertelnoten
}

// ---------------------------------------------------------------- Vokaltrakt
// Rohr aus 32 Kammern, Stimmlippen zu, Lippen offen. Seine Eigenfrequenzen sind die Formanten.
namespace mund {
using namespace ::mundtab;
constexpr int nF = 8, nT = 129;
inline float flaeche(float vokal, float x) {      // vokal 0..1: U O A E I
    const float v = klemm(vokal, 0.f, 1.f) * float(nV - 1); const int i = std::min(nV - 2, int(v)); const float t = v - float(i); float a = 0;
    for (int k = 0; k < nK; ++k) a += ((1 - t) * ::mundtab::koeff[i][k] + t * ::mundtab::koeff[i + 1][k]) * std::cos(float(k + 1) * kPi * x);
    return std::exp(a);
}
struct Tabelle {
    float f[nT][nF];
    Tabelle() { for (int j = 0; j < nT; ++j) {
        double A[nR], d[nR], e2[nR]{}; const double dx = double(laenge) / nR, c2 = double(schall) * schall / (4 * 9.8696044010894);
        for (int i = 0; i < nR; ++i) A[i] = double(flaeche(float(j) / float(nT - 1), (float(i) + .5f) / float(nR)));
        for (int i = 0; i < nR; ++i) { const double l = i ? (A[i - 1] + A[i]) / 2 : 0, r = i < nR - 1 ? (A[i] + A[i + 1]) / 2 : 2 * A[i]; d[i] = (l + r) / (A[i] * dx * dx); if (i) e2[i] = l * l / (A[i - 1] * A[i] * dx * dx * dx * dx); }
        for (int m = 0; m < nF; ++m) { double lo = 0, hi = 16000.0 * 16000.0 / c2; // Sturm-Bisektion der symmetrischen Dreibandmatrix
            for (int it = 0; it < 46; ++it) { const double x = .5 * (lo + hi); int unter = 0; double q = 1; for (int i = 0; i < nR; ++i) { q = d[i] - x - (i ? e2[i] / (q == 0 ? 1e-30 : q) : 0); if (q < 0) ++unter; } (unter > m ? hi : lo) = x; }
            f[j][m] = float(std::sqrt(.5 * (lo + hi) * c2)); } } }
    float hol(float vokal, int m) const { const float v = klemm(vokal, 0.f, 1.f) * float(nT - 1); const int i = std::min(nT - 2, int(v)); return f[i][m] + (v - float(i)) * (f[i + 1][m] - f[i][m]); }
};
inline const Tabelle& tabelle() { static const Tabelle t; return t; }
inline float groesse(float x) { return std::pow(2.f, 1.5f * x); }  // 1 = Mensch, 2.8 = Riese, 0.35 = Insekt
}

// ---------------------------------------------------------------- LFO
constexpr int kFormen = 15, kZiele = 41;
// Verlauf -1..1 bei Phase 0..1. Zufallsformen (4, 5) rechnet der Synth selbst.
inline float lfoForm(int form, float p, const std::atomic<float>* kurve) {
    switch (form) {
    case 0: return std::sin(2 * kPi * p);
    case 1: return 1 - 4 * std::abs(p - .5f);
    case 2: return 1 - 2 * p;
    case 3: return p < .5f ? 1.f : -1.f;
    case 6: return 2 * p - 1;
    case 7: return p < .25f ? 1.f : -1.f;
    case 8: return 2 * std::exp(-6 * p) - 1;                                   // Zupfer
    case 9: return 2 * std::exp(-6 * (1 - p)) - 1;                             // Anschwellen
    case 10: return -1 + 2.f / 3.f * std::floor(p * 4);                        // Treppe
    case 11: { float t = p, l = .5f, h = 1; while (t > l && l > .02f) { t -= l; l *= .62f; h *= .55f; } const float x = klemm(t / l, 0.f, 1.f); return 2 * h * 4 * x * (1 - x) - 1; } // Huepfball
    case 12: { auto b = [](float x, float m, float w) { const float d = (x - m) / w; return std::exp(-d * d); }; return 2 * klemm(b(p, .12f, .045f) + .65f * b(p, .34f, .06f), 0.f, 1.f) - 1; } // Herzschlag
    case 13: return .72f * std::sin(2 * kPi * p) + .42f * std::sin(6 * kPi * p);
    case 14: { const float x = p * kKurve; const int i = int(x) % kKurve; const float t = x - std::floor(x); return (1 - t) * kurve[i].load(std::memory_order_relaxed) + t * kurve[(i + 1) % kKurve].load(std::memory_order_relaxed); }
    default: return 0;
    }
}
inline float lfoViertel(int sync) { constexpr float t[] = {0, 32, 16, 8, 4, 2, 1, 2 / 3.f, .5f, 1 / 3.f, .25f, 1 / 6.f, .125f}; return t[std::max(0, std::min(12, sync))]; } // Laenge in Vierteln, 0 = frei

// Ziele fuer LFO und Modrad. 1..6 sind die grossen Regler der aktiven Engine, 10 Tonhoehe, 11 Lautstaerke, 35..40 LFO-Tempi.
struct ZielInfo { float Werte::* m; float lo, hub; };
inline const ZielInfo& zielInfo(int z) {
    static const ZielInfo t[35] = {{}, {}, {}, {}, {}, {}, {}, {&Werte::ort, 0, .5f}, {&Werte::abkling, 0, .5f}, {&Werte::cut, 0, .5f}, {}, {}, {&Werte::rauschen, 0, 1}, {&Werte::strich, 0, 1},
        {&Werte::schlag, 0, .5f}, {&Werte::haerte, 0, .5f}, {&Werte::extern_, 0, 1}, {&Werte::hell, 0, .5f}, {&Werte::a, 0, .5f}, {&Werte::d, 0, .5f}, {&Werte::s, 0, 1}, {&Werte::rel, 0, .5f}, {&Werte::reso, 0, .5f}, {&Werte::filtHuelle, -1, 1}, {&Werte::drive, 0, .5f},
        {&Werte::delay, 0, .5f}, {&Werte::delayFb, 0, .5f}, {&Werte::hall, 0, .5f}, {&Werte::hallGroesse, 0, .5f}, {&Werte::gleiten, 0, .5f}, {&Werte::charakter, -1, 1}, {&Werte::farbe, -1, 1}, {&Werte::laenge, -1, 1}, {&Werte::bewegung, 0, .5f}, {&Werte::raum, -1, 1}};
    return t[z >= 0 && z < 35 ? z : 0];
}
inline bool bipolar(int engine, int regler) { constexpr bool b[kEngines][6] = {{0, 0, 0, 0, 0, 1}, {0, 0, 0, 0, 0, 0}, {1, 1, 1, 0, 0, 0}, {0, 1, 0, 0, 0, 0}, {0, 1, 0, 0, 0, 0}, {0, 0, 0, 0, 1, 0}, {0, 0, 1, 0, 0, 0}}; return b[engine][regler]; }

struct alignas(32) Bank {        // Moden als parallele Felder, damit der Compiler vektorisieren kann
    float q[kModen], p[kModen], K[kModen], d[kModen], we[kModen], wl[kModen], wr[kModen], g[kModen], ia[kModen];
};

// ---------------------------------------------------------------- Stimme
struct Stimme {
    enum { Aus, An, Aus_kling, Schnell } zustand = Aus;
    int note = -1, engine = 0; uint32_t alter = 0; bool gehalten = false;
    float vel = 0, ton = 60, zielTon = 60, env = 0; int phaseEnv = 0;
    float fs = 48000; Bank b; int n = 0; Zufall z;
    // Anschlag
    int hitPos = 0, hitLen = 0; float hitAmp = 0; float nz = 0;
    // Zeitkristall
    float takt = 0, taktInc = 0, eps = 0, beta = 1, wMittel = 0, wNorm = 1, sAlt = 0, wettb = 0; float rissUhr = 0; bool rissAn = false;
    float spann = 0, eAlt = 0, eNorm = 1, bogenK = 1, haarK = .1f, haar = 0, umlauf = 0;
    // Gedaechtnis
    float u[kMaxKette + 2], v[kMaxKette + 2], kf[kMaxKette + 2], kz[kMaxKette + 2], ep[kMaxKette + 2], arbeit[kMaxKette + 2];
    int N = 0; float zeile = 0, streck = 1, sig1 = 0, dK = 1, dc = 0, dc2 = 0;
    // Objekt
    ObjektModell const* oa = nullptr; ObjektModell const* ob = nullptr; double restPos = 0; bool restAn = false;
    // Saite
    float ring[2][kRing]{}; int rpos = 0; float rD[2]{}, rG = 0, rA = 0, rC = 0, rLp[2]{}, rDc[2]{}, rAx[2][4]{}, rAy[2][4]{}, leben = 0, kipp = 0, zweit = 0, dreh = 0, ringPh = 0, flirrPh = 0, flirr = 0, zupfNz[2]{};
    int zupfPos = 0; uint32_t zupfKeim = 1; float zupfOrt = .2f; bool matt = false;
    // Gitarre
    int saitenNr = 0, modell = 1; bool hammer = false; float gA[2]{}, gG[2]{}, gLp[2]{}, zupfLp[2]{}, zupfK = .5f, geraeusch = 0, dispF = 0, dispC = 0, tonab = .15f; int brems = -1;
    // Gesang
    static constexpr int kSaenger = 5;
    float gp[kSaenger]{}, gInc[kSaenger]{}, gDrift[kSaenger]{}, gZiel[kSaenger]{}, gPegel[kSaenger]{}, gPan[kSaenger]{}, fy1[2][mund::nF]{}, fy2[2][mund::nF]{}, fA[2][mund::nF]{}, fB[2][mund::nF]{}, fC[2][mund::nF]{};
    float vokal = .5f, wesen = 0, oq = .6f, tiltK = .5f, tilt[2]{}, tilt2[2]{}, hauch = 0, koerperAnteil = 0, stimmNorm = 1, bankNorm = 0, offenheit = 0;
    // Ausgang
    float ic1l = 0, ic2l = 0, ic1r = 0, ic2r = 0, fg = 1, fk = 1, fa1 = 0, fa2 = 0, fa3 = 0; bool offen = true;
    float pegel = 1, pegelZiel = 1, envA = 0, envD = 0, envR = 0, envS = 1, laut = 0;
    float rauschen = 0, strich = 0, extern_ = 0, nzK = .5f, norm = 1, f0 = 220;
    float bildUhr = 0; bool frisch = false; BildPuffer* bp = nullptr; bool bildFaellig = false, halb = false;

    bool aktiv() const { return zustand != Aus; }

    void starte(int nt, float ve, const Werte& w, float vonTon, const ObjektModell* a, const ObjektModell* bb, uint32_t t, bool weich) {
        const bool neu = !aktiv() || engine != w.engine || weich == false; hammer = !neu && engine == Klampfe && gehalten && note != nt && std::abs(note - nt) <= 5;
        note = nt; vel = ve; zielTon = float(nt); alter = t; gehalten = true;
        if (neu) {
            engine = w.engine; std::memset(static_cast<void*>(&b), 0, sizeof b);
            for (int i = 0; i < kMaxKette + 2; ++i) u[i] = v[i] = ep[i] = arbeit[i] = kf[i] = kz[i] = 0;
            ton = w.gleiten > 0 ? vonTon : zielTon; env = 0; takt = 0; sAlt = eAlt = 0; dc = dc2 = 0; umlauf = 0; N = 0; rissAn = false; rissUhr = 0;
            std::memset(ring, 0, sizeof ring); std::memset(rAx, 0, sizeof rAx); std::memset(rAy, 0, sizeof rAy); for (int i = 0; i < 2; ++i) rLp[i] = rDc[i] = zupfNz[i] = gLp[i] = zupfLp[i] = 0; dispF = 0; rpos = 0; ringPh = 0;
            ic1l = ic2l = ic1r = ic2r = 0; std::memset(fy1, 0, sizeof fy1); std::memset(fy2, 0, sizeof fy2); tilt[0] = tilt[1] = tilt2[0] = tilt2[1] = 0; nz = 0; haar = 0; laut = 0; bildUhr = 0; frisch = true;
        }
        oa = a; ob = bb;
        z.s = 0xA341316Cu ^ (t * 2654435761u) ^ uint32_t(nt * 7919); if (!z.s) z.s = 1;
        zustand = An; phaseEnv = 0;
        hitPos = 0; const float h = klemm(w.haerte + (ve - .7f) * .35f, 0.f, 1.f);
        hitLen = std::max(2, int(fs * expo(1.f - h, .00006f, .009f)));
        hitAmp = w.schlag * w.schlag * (.15f + .85f * ve * ve);
        if (!neu && engine == Saite) for (auto& q : ring) for (float& x : q) x *= .35f;   // das Plektrum haelt die schwingende Saite kurz an
        brems = !neu && engine == Klampfe && !hammer ? 0 : -1;
        matt = false; zupfPos = 0; zupfKeim = z.naechste(); zupfOrt = w.ort;
        restPos = 0; restAn = engine == Objekt && w.r[Objekt][5] > .001f;
        regler(w, 0.f, true);
    }
    void loslassen() { gehalten = false; if (zustand == An) zustand = Aus_kling; }
    void abwuergen() { if (aktiv()) zustand = Schnell; }

    // ------------------------------------------------------------ alle kTakt Samples
    void regler(const Werte& w, float tonPlus, bool sofort) {
        const float dt = float(kTakt) / fs;
        const float gz = wert::gleit(w.gleiten);
        if (gz > 0 && !sofort) { const float s = dt / gz * 12.f; ton += klemm(zielTon - ton, -s * std::max(1.f, std::abs(zielTon - ton) / 12.f), s * std::max(1.f, std::abs(zielTon - ton) / 12.f)); } else if (gz <= 0) ton = zielTon;
        f0 = klemm(440.f * std::pow(2.f, (ton + tonPlus - 69.f) / 12.f), 8.f, .42f * fs);
        envA = 1.f - std::exp(-3.f / (wert::attack(w.a) * fs)); envD = 1.f - std::exp(-1.f / (.3f * wert::decay(w.d) * fs));
        envR = 1.f - std::exp(-1.f / (.25f * wert::decay(w.rel) * fs + 1.f)); envS = w.s;
        extern_ = w.extern_; nzK = expo(w.haerte, .03f, 1.f);
        const float sg = 6.91f / wert::t60(w.abkling);
        rauschen = w.rauschen * w.rauschen * std::sqrt(4.f * (sg + 2.f) / fs) * .42f / std::pow(nzK / (2 - nzK), .25f);
        strich = w.strich * (.4f + .6f * vel);
        const float dunkel = (1.f - w.hell) * (1.f - w.hell);
        const float* r = w.r[engine];
        switch (engine) {
        case Zeitkristall: kristall(r, w, sg, dunkel); break;
        case Gedaechtnis: kette(r, w, sg, dunkel, sofort); break;
        case Objekt: koerper(r, w, sg, dunkel); break;
        case Geometrie: raum(r, w, sg, dunkel, dt); break;
        case Saite: saite(r, w, dunkel, dt); break;
        case Klampfe: gitarre(r, w); break;
        default: gesang(r, w, sg, dunkel, dt, sofort && frisch); break;
        }
        const float c = wert::cutoff(klemm(w.cut + w.filtHuelle * env, 0.f, 1.f));
        offen = w.cut >= .999f && w.filtHuelle == 0 && w.reso < .001f;
        fg = std::tan(kPi * std::min(c, .45f * fs) / fs); fk = 2.f - 1.94f * w.reso;
        fa1 = 1.f / (1.f + fg * (fg + fk)); fa2 = fg * fa1; fa3 = fg * fa2;
        pegelZiel = .5f + .5f * vel;
        if (sofort && frisch) pegel = pegelZiel;
    }
    float daempf(float sigma) const { return std::exp(-2.f * std::min(sigma, .2f * fs) / fs); } // wirkt nur auf p, daher doppelt
    static float steif(float f, float fs) { const float s = std::sin(kPi * std::min(f, .33f * fs) / fs); return 4.f * s * s; }

    // Engine 1: Medium, dessen Steifigkeit mit 2 f0 pulsiert. Bei raeumlich gleichmaessiger Modulation
    // bleibt die Wellenzahl erhalten, jede Mode ist ein parametrischer Oszillator. Moden in den
    // Impulsluecken (Vielfache der halben Taktfrequenz) wachsen, alle anderen klingen ab.
    void kristall(const float* r, const Werte& w, float sg, float dunkel) {
        n = kModen; taktInc = 2.f * f0 / fs;
        eps = .85f * r[0]; beta = .02f + 42.f * r[1] * r[1];
        // Mittelwert von exp(beta(cos-1)), damit der Puls die mittlere Steifigkeit nicht verschiebt
        float m = 0; for (int i = 0; i < 64; ++i) m += std::exp(beta * (std::cos(2 * kPi * (float(i) + .5f) / 64.f) - 1.f)); wMittel = m / 64.f; wNorm = 2.f / (1.f - std::exp(-2.f * beta));
        const float dichte = 1.f + 3.f * r[2]; wettb = r[3];
        const float rate = wert::risse(r[4]);
        if (rate > 0) { rissUhr += rate * float(kTakt) / fs; if (rissUhr >= 1.f) { rissUhr -= std::floor(rissUhr); rissAn = !rissAn; } } else { rissAn = false; rissUhr = 0; }
        const float sprung = rissAn ? std::pow(2.f, r[5] * 2.f) : 1.f;
        const float neigung = 1.9f - 1.55f * w.hell, xe = .03f + .94f * w.ort;
        for (int i = 0; i < n; ++i) {
            const float v = float(i + 1) / dichte, f = f0 * v * sprung; const bool gut = f < .30f * fs;
            const float vv = std::max(.6f, v);
            b.K[i] = gut ? steif(f, fs) : 0.f;
            b.d[i] = gut ? daempf(sg * (1.f + dunkel * 30.f * std::pow(f / 4000.f, 1.3f))) : 0.f;
            const float A = .5f * std::pow(vv, -neigung);
            b.ia[i] = 1.f / (A * A);
            b.g[i] = gut ? 2.f * kPi * f / fs * eps * .32f : 0.f;       // geschaetzte Wachstumsrate
            b.we[i] = gut ? std::sin(kPi * xe * float(i + 1) / dichte) * std::pow(vv, -.35f) : 0.f;
            const float ph = std::sin(float(i) * 2.399f);
            b.wl[i] = gut ? 1.f - .42f * ph : 0.f; b.wr[i] = gut ? 1.f + .42f * ph : 0.f;
        }
        norm = .62f; spann = 0;
    }

    // Engine 2: Kette aus Massen und Federn. Jede Feder kann fliessen (bleibende Verformung) und
    // ermueden; die Ermuedung landet in der gemeinsamen Material-Landkarte.
    Material* mat = nullptr;
    void kette(const float* r, const Werte& w, float sg, float dunkel, bool /*sofort*/) {
        zeile = klemm(float(note) * .5f, 0.f, kZeilen - 1.001f);
        if (N == 0) { const float s = std::sin(kPi * f0 / fs) / .58f; N = int(klemm(kPi / (2.f * std::asin(std::min(.99f, s))), 4.f, float(kMaxKette))); }
        const float lam = std::sin(kPi * std::min(f0, .30f * fs) / fs) / std::sin(kPi / float(2 * N)), l2 = lam * lam;
        streck = wert::streck(r[0]);
        const float klirr = r[3], verzug = r[4];
        const int z0 = int(zeile); const float zt = zeile - float(z0);
        float sum = 0;
        for (int i = 0; i < N; ++i) {
            const float s = (float(i) + .5f) / float(N) * float(kSpalten) - .5f; const int s0 = int(klemm(s, 0.f, kSpalten - 2.f)); const float st = klemm(s - float(s0), 0.f, 1.f);
            float D = mat ? (1 - zt) * ((1 - st) * mat->lies(z0, s0) + st * mat->lies(z0, s0 + 1)) + zt * ((1 - st) * mat->lies(z0 + 1, s0) + st * mat->lies(z0 + 1, s0 + 1)) : 0.f;
            D *= w.matAnteil; kz[i] = 1.f - .93f * D; kf[i] = 1.f - .93f * D * (1.f - klirr);  // Zug / Druck: offener und geschlossener Riss
            const float cw = std::cos(kPi * (float(i) + .5f) / float(N)); sum += 4.f * cw * cw / (kz[i] + kf[i]); // Rayleigh ueber die Kraft: sie laeuft glatt durch weiche Stellen
        }
        const float langs = sum / float(N), komp = std::pow(langs, 1.f - verzug);
        for (int i = 0; i < N; ++i) { const float a = std::min(.96f, l2 * komp * kz[i]), c = std::min(.96f, l2 * komp * kf[i]); kz[i] = a; kf[i] = c; }
        dK = daempf(sg); sig1 = klemm((.002f + .16f * dunkel) * std::min(1.f, l2 / .336f), 0.f, .2f);
        norm = 2.f * klemm(std::pow(streck / .3f, -.35f), .8f, 3.f); ortKette = w.ort;
        haerteKette = w.haerte;
    }
    float ortKette = .2f, haerteKette = .5f;

    // Verschleiss dieser Stimme in die Landkarte schreiben
    void verschleiss(const Werte& w) {
        if (engine != Gedaechtnis || !mat || N < 1) return;
        const float rate = w.frost ? 0.f : w.r[1][1] * w.r[1][1] * 260.f, rz = .55f + 5.f * w.r[1][5], rs = .6f + 2.5f * w.r[1][5];
        float buf[kSpalten]{}; bool was = false;
        for (int i = 0; i < N; ++i) if (arbeit[i] > 0) { buf[std::min(kSpalten - 1, i * kSpalten / N)] += arbeit[i]; arbeit[i] = 0; was = true; }
        if (!was || rate <= 0) return;
        for (int s = 0; s < kSpalten; ++s) { const float g = std::min(.12f, buf[s] * rate); if (g > 2e-5f) mat->verletze(zeile, float(s), g, rz, rs); }
    }

    void energieMass() { float s = 0; for (int i = 0; i < n; ++i) s += b.we[i] * b.we[i]; eNorm = 1.f / std::max(.05f, s); }

    // Engine 3: Moden eines Koerpers, neu dimensioniert statt schneller abgespielt
    void koerper(const float* r, const Werte& w, float sg, float dunkel) {
        if (!oa || !ob) { n = 0; return; }
        const float gr = std::pow(2.f, 2.f * r[0]), mt = r[1], bieg = 1.f + .6f * r[2], kreuz = r[3];
        spann = r[4] * r[4] * 1.6f;
        n = std::max(oa->n, ob->n); if (kreuz < .001f) n = oa->n; else if (kreuz > .999f) n = ob->n;
        const float zeit = sg / 1.93f;                 // Abklingen 50 % = natuerlich
        const float sA = f0 / oa->grund, sB = f0 / ob->grund, x = .02f + .96f * w.ort;
        float e = 0;
        for (int i = 0; i < n; ++i) {
            auto lies = [&](const ObjektModell& o, float s, float& f, float& si, float& a) {
                const int j = std::min(i, o.n - 1); const bool da = i < o.n; const float vh = o.f[j] / o.grund;
                f = o.grund * std::pow(vh, bieg);      // Frequenz am Original
                // Koerper, der bei Note f0 klingt und gr-mal so gross ist: Gesetz bei seiner wahren Frequenz auswerten
                const float fw = f * s / gr, ges = o.da + o.db * f * f, neu = (o.da + o.db * fw * fw) / std::sqrt(gr);
                si = o.sigma[j] * neu / ges; f *= s; a = da ? o.amp[j] : 0.f;
                if (mt > 0) si *= std::pow((.25f + 2.e-8f * f * f) / si, mt * .9f);
                else if (mt < 0) si *= std::pow((14.f + .03f * f) / si, -mt * .9f);
                a *= std::pow(std::max(.2f, vh), -.5f * std::log2(gr) * .6f);
            };
            float f, si, a;
            if (kreuz < .001f) lies(*oa, sA, f, si, a);
            else if (kreuz > .999f) lies(*ob, sB, f, si, a);
            else { float f2, s2, a2; lies(*oa, sA, f, si, a); lies(*ob, sB, f2, s2, a2); f = f * std::pow(f2 / f, kreuz); si = si * std::pow(s2 / si, kreuz); a += kreuz * (a2 - a); }
            if (w.objHarm > 0) { const float v = f / f0; f *= std::pow(std::max(1.f, std::floor(v + .5f)) / v, w.objHarm); }
            const bool gut = f < .30f * fs && f > 12.f;
            // angenommene Modenform cos(k pi x): der Ort hebt und loescht Teiltoene
            const float form = .25f + .75f * std::abs(std::cos(kPi * x * float(i % 17 + 1)));
            const float ph = std::sin(float(i) * 2.399f);
            b.K[i] = gut ? steif(f, fs) : 0.f; b.d[i] = gut ? daempf(si * zeit * (1.f + dunkel * 12.f * std::pow(f / 4000.f, 1.2f) - dunkel * .0f)) : 0.f;
            b.we[i] = gut ? form : 0.f; b.wl[i] = gut ? a * (1 - .4f * ph) : 0.f; b.wr[i] = gut ? a * (1 + .4f * ph) : 0.f;
            if (gut) e += a * a * form * form;
        }
        norm = .85f / std::sqrt(std::max(.05f, e)); energieMass();
    }

    // Engine 4: Trommel in d Dimensionen und gekruemmtem Raum, Frequenzen aus der gerechneten Tabelle
    void raum(const float* r, const Werte& w, float sg, float dunkel, float dt) {
        n = geo::nL * geo::nN * 2;
        const float d = wert::dimension(klemm(r[0], 0.f, 1.f));
        umlauf += dt * (.25f + 2.4f * r[5]); if (umlauf > 1) umlauf -= 1;
        const float K = klemm(wert::kruemmung(r[1]) + r[5] * 6.f * std::sin(2 * kPi * umlauf), -12.5f, 6.f);
        const float om = wert::rotation(r[2]), harm = r[3]; spann = r[4] * r[4] * 1.6f;
        const float di = (d - geo::dMin) / (geo::dMax - geo::dMin) * float(geo::nD - 1); const int i0 = std::min(geo::nD - 2, int(di)); const float it = di - float(i0);
        int k0 = 0; while (k0 < geo::nK - 2 && geo::kGitter[k0 + 1] < K) ++k0; const float kt = klemm((K - geo::kGitter[k0]) / (geo::kGitter[k0 + 1] - geo::kGitter[k0]), 0.f, 1.f);
        auto T = [&](int i, int k, int l, int m) { return geo::tab[((i * geo::nK + k) * geo::nL + l) * geo::nN + m]; };
        const float grund = (1 - it) * ((1 - kt) * T(i0, k0, 0, 0) + kt * T(i0, k0 + 1, 0, 0)) + it * ((1 - kt) * T(i0 + 1, k0, 0, 0) + kt * T(i0 + 1, k0 + 1, 0, 0));
        const float rho = .03f + .93f * w.ort; float e = 0;
        for (int l = 0; l < geo::nL; ++l) {
            // Zahl der Winkelmoden in d Dimensionen: (2l+d-2)/l! * (d-1)d...(d+l-3); in 1D bleiben nur l=0 und 1
            float viel = 1; if (l == 1) viel = d; else if (l > 1) { viel = (2.f * float(l) + d - 2.f); for (int j = 0; j <= l - 2; ++j) viel *= (d - 1.f + float(j)); for (int j = 2; j <= l; ++j) viel /= float(j); }
            const float gew = l == 0 ? 1.f : std::pow(std::max(0.f, viel), .28f) * std::pow(rho, .45f * float(l)) * .95f;
            for (int m = 0; m < geo::nN; ++m) {
                float v = ((1 - it) * ((1 - kt) * T(i0, k0, l, m) + kt * T(i0, k0 + 1, l, m)) + it * ((1 - kt) * T(i0 + 1, k0, l, m) + kt * T(i0 + 1, k0 + 1, l, m))) / grund;
                if (harm > 0) { const float z1 = std::max(1.f, std::floor(v + .5f)); v *= std::pow(z1 / v, harm); }
                const float a = gew * std::abs(std::cos((float(m) + .5f) * kPi * rho * .9f)) / (1.f + .30f * float(l) + .45f * float(m));
                for (int s = 0; s < 2; ++s) {
                    const int i = (l * geo::nN + m) * 2 + s; const bool leer = l == 0 && s == 1;
                    const float f = f0 * v + (s ? -1.f : 1.f) * om * float(l); const bool gut = !leer && f < .30f * fs && f > 12.f;
                    b.K[i] = gut ? steif(f, fs) : 0.f; b.d[i] = gut ? daempf(sg * (.8f + .2f * v) * (1.f + dunkel * 30.f * std::pow(f / 4000.f, 1.3f))) : 0.f;
                    b.we[i] = gut ? a : 0.f; const float pan = l == 0 ? 0.f : (s ? .55f : -.55f);
                    b.wl[i] = gut ? 1 - pan : 0.f; b.wr[i] = gut ? 1 + pan : 0.f; if (gut) e += a * a;
                }
            }
        }
        norm = .8f / std::sqrt(std::max(.05f, e)); energieMass();
    }

    // Engine 5: Stimmlippen (KLGLOTT-Puls) treiben einen Vokaltrakt, dessen Resonanzen aus der Rohrform berechnet sind.
    // An Stelle der Stimmlippen kann auch ein Koerper aus der Objekt-Engine schwingen: dann spricht der Gong.
    void gesang(const float* r, const Werte& w, float sg, float dunkel, float dt, bool neu) {
        vokal = r[0]; wesen = r[1]; const float press = r[2], chor = r[4]; hauch = r[3] * r[3]; koerperAnteil = r[5];
        const auto& T = mund::tabelle(); const float gr = 1.f / mund::groesse(wesen);
        oq = .86f - .52f * press; const float fT = std::min(.4f * fs, expo(klemm(.55f * w.hell + .45f * press, 0.f, 1.f), 350.f, 9000.f)); tiltK = 1.f - std::exp(-2 * kPi * fT / fs);
        constexpr float versatz[kSaenger] = {0, -.14f, .12f, -.24f, .22f}, pan[kSaenger] = {0, -.8f, .8f, .45f, -.45f}; float s2 = 0;
        for (int j = 0; j < kSaenger; ++j) {
            if (neu) { gp[j] = j ? z.uni() : 0.f; gDrift[j] = gZiel[j] = 0; } if (z.uni() < dt * 5.f) gZiel[j] = z.bi();
            gDrift[j] += dt * 9.f * (gZiel[j] - gDrift[j]);       // kein Mensch haelt einen Ton ganz still
            gInc[j] = std::min(.45f, f0 / fs * std::pow(2.f, (versatz[j] * chor + gDrift[j] * (.03f + .16f * chor)) / 12.f)); gPegel[j] = j ? std::min(1.f, 1.6f * chor) : 1.f; gPan[j] = pan[j] * chor; s2 += gPegel[j] * gPegel[j]; }
        for (float& g : gPegel) g /= std::sqrt(s2);
        float F[mund::nF]; for (int m = 0; m < mund::nF; ++m) F[m] = T.hol(vokal, m) * gr;
        // Singt jemand hoeher als sein erster Formant, oeffnet er den Mund und zieht ihn mit
        F[0] = std::max(F[0], .97f * f0); F[1] = std::max(F[1], 1.15f * F[0]); for (int m = 2; m < mund::nF; ++m) F[m] = std::max(F[m], 1.05f * F[m - 1]);
        float Bw[mund::nF]; for (int m = 0; m < mund::nF; ++m) { const float fh = F[m] / gr / 1000.f; Bw[m] = std::max(30.f, (58.f + 22.f * fh + 13.f * fh * fh) * gr); }
        for (int c = 0; c < 2; ++c) { const float ver = 1.f + (c ? .028f : -.028f) * chor; for (int m = 0; m < mund::nF; ++m) { const float f = F[m] * ver;
            if (f > .46f * fs) { fA[c][m] = 1; fB[c][m] = fC[c][m] = 0; continue; } const float R = std::exp(-kPi * std::min(Bw[m], .2f * fs) / fs); fC[c][m] = -R * R; fB[c][m] = 2 * R * std::cos(2 * kPi * f / fs); fA[c][m] = 1 - fB[c][m] - fC[c][m]; } }
        // Lautheit angleichen: Pegel der ersten Teiltoene hinter Quelle und Formanten
        float e = 1e-6f; for (int h = 1; h <= 20; ++h) { const float f = f0 * float(h); if (f > .45f * fs) break; float g = 1.f / (float(h) * (1 + (f / fT) * (f / fT))); for (int m = 0; m < 5; ++m) { const float a = F[m] * F[m], q = a - f * f; g *= a / std::sqrt(q * q + Bw[m] * f * Bw[m] * f); } e += g * g; }
        const float zn = .30f / std::sqrt(e); stimmNorm = neu ? zn : stimmNorm + .12f * (zn - stimmNorm);
        if (koerperAnteil > .001f) { const float glatt[6]{}; koerper(glatt, w, sg, dunkel); bankNorm = norm * 1.4f; } else n = 0;
        norm = 1.f; spann = 0;
    }
    void schrittGesang(float kraft, float ext, float& L, float& R) {
        float q[2]{}; const float ton = (1 - koerperAnteil) * (1.f - .9f * hauch); float auf = 0;
        for (int j = 0; j < kSaenger; ++j) {
            if (gPegel[j] < 1e-4f) continue; gp[j] += gInc[j]; if (gp[j] >= 1) gp[j] -= 1; const float t = gp[j]; float g = 0;
            if (t < oq) { const float x = t / oq; g = 2 * x - 3 * x * x; if (!j) auf = 6.75f * x * x * (1 - x); }
            const float d = (t - oq) / gInc[j]; if (d > -1 && d < 0) g += .5f * (1 + d) * (1 + d); else if (d >= 0 && d < 1) g -= .5f * (1 - d) * (1 - d); // PolyBLEP am Verschluss
            g *= gPegel[j]; q[0] += g * (1 - gPan[j]); q[1] += g * (1 + gPan[j]);
        }
        offenheit = auf; float bl = 0, br = 0; if (n > 0) { schrittBank(kraft, bl, br); bl *= bankNorm * koerperAnteil; br *= bankNorm * koerperAnteil; }
        const float luft = z.bi() * (hauch * (.10f + .32f * auf) * (1 - koerperAnteil)) + kraft * .9f + ext;
        const float roh_[2] = {q[0] * ton + bl, q[1] * ton + br};
        for (int c = 0; c < 2; ++c) { tilt[c] += tiltK * (roh_[c] - tilt[c]); tilt2[c] += tiltK * (tilt[c] - tilt2[c]); float x = (tilt2[c] + luft) * stimmNorm;
            for (int m = 0; m < mund::nF; ++m) { const float y = fA[c][m] * x + fB[c][m] * fy1[c][m] + fC[c][m] * fy2[c][m]; fy2[c][m] = fy1[c][m]; fy1[c][m] = y; x = y; } (c ? R : L) = x; }
    }

    // Engine 6: Karplus-Strong mit Gegenkraft. Die klassische Schleife mittelt Nachbarn (Diffusion) und stirbt aus.
    // Hier waechst jeder Wert bei jedem Umlauf auf einen festen Hub zu: x += r x (1 - x^2/A^2), die Allen-Cahn-Gleichung.
    // Aus dem Zupfgeraeusch bilden sich Inseln, die verschmelzen: der Klang waechst, statt nur zu verklingen.
    void saite(const float* r, const Werte& w, float dunkel, float dt) {
        using C = std::complex<float>;
        const float weichm = std::max(0.f, 1 - 2 * r[0]), glas = std::max(0.f, 2 * r[0] - 1);
        leben = .22f * r[1] * r[1]; kipp = .5f * r[2] * r[2]; zweit = r[3]; dreh = .02f * r[3];
        rA = klemm(.02f + .55f * dunkel + .38f * weichm * weichm, 0.f, .93f);
        flirrPh += dt * (.25f + 5.f * r[5]); if (flirrPh > 1) flirrPh -= 1; flirr = .006f * r[5] * r[5] + .0015f * r[5];
        const float dmax = .08f * fs / f0; rC = -std::min(.80f * glas, dmax > 1 ? (dmax - 1) / (dmax + 1) : 0.f);
        const float T = matt ? .07f : wert::t60(w.abkling); if (matt) { leben = 0; rA = std::max(rA, .6f); }
        for (int s = 0; s < 2; ++s) {
            const float f = std::min(.12f * fs, f0 * (s ? std::pow(2.f, std::round(r[4] * 12.f) / 12.f + .0022f * r[5]) : 1.f)) * (1.f + (s ? -flirr : flirr) * std::sin(2 * kPi * flirrPh));
            const float o = 2 * kPi * f / fs; const C e = std::polar(1.f, -o); const C lp = (1 - rA) / (1.f - rA * e), ap = (rC + e) / (1.f + rC * e);
            const float phase = std::arg(lp) + (rC < 0 ? 4 * std::arg(ap) : 0.f);  rD[s] = klemm(fs / f + phase / o, 2.f, float(kRing - 8));
            // Gleichanteil ueber genau eine Periode messen: trifft keinen Teilton und verstimmt deshalb nichts
            const int per = std::max(1, int(fs / f + .5f)); float m = 0; for (int i = 1; i <= per; ++i) m += ring[s][(rpos - i) & (kRing - 1)]; rDc[s] = .5f * m / float(per);
            if (!s) rG = std::min(.99995f, std::pow(10.f, -3.f / (f * T)) / std::abs(lp));
        }
        norm = 1.f; spann = 0; n = 0;
    }
    // Engine 7: Gitarrensaite als Wellenleiter fuer die Kraft am Steg. Zwei Schwingungsebenen mit eigener Daempfung ergeben
    // den typischen doppelten Ausklang, ein Allpass die Steifigkeit, Anschlaglage und Plektrum die Form des Anstosses.
    void gitarre(const float* r, const Werte& w) {
        const auto& g = gitarren[modell]; const float bund = float(note - stimmung[saitenNr]), okt = std::log2(std::max(20.f, f0) / 82.4f);
        const float lang = wert::t60(w.abkling) / wert::t60(.5f), hellF = std::pow(2.f, 3.2f * (w.hell - .6f));
        float T0 = g.t0 * std::pow(2.f, -.32f * okt) * lang, Th = g.tH * std::pow(2.f, -.25f * okt) * hellF * std::pow(2.f, -4.2f * r[0]) * std::min(2.f, std::sqrt(lang));
        if (r[1] > 0) { T0 *= std::pow(.22f / std::max(.22f, T0), std::pow(r[1], .7f)); Th *= std::pow(.035f / std::max(.035f, Th), std::pow(r[1], .6f)); }
        if (zustand == Aus_kling) { const float a = .10f + 1.6f * w.rel * w.rel * w.rel * 4.f; T0 = std::min(T0, a); Th = std::min(Th, .4f * a); } // Finger geht von der Saite
        if (matt) { T0 = std::min(T0, .09f); Th = std::min(Th, .03f); }
        tonab = g.ta; geraeusch = r[5];
        const float f = std::min(f0, .1f * fs) * (1.f + (g.elektrisch ? .003f : .008f) * std::min(1.f, eAlt)), fh = std::max(5000.f, 2.2f * f), wh = 2 * kPi * std::min(fh, .45f * fs) / fs;   // harter Anschlag dehnt die Saite: Ton beginnt etwas hoeher
        for (int s = 0; s < 2; ++s) {
            const float fp = f * (s ? 1.00022f : .99985f), o = 2 * kPi * fp / fs, t = T0 * (s ? 1.5f : .42f);
            const float G0 = std::pow(10.f, -3.f / (fp * t)), Gh = std::min(.9999f * G0, std::pow(10.f, -3.f / (fp * std::min(.62f * Th, t)))), q = (Gh / G0) * (Gh / G0);
            const float p = (std::cos(o) - q * std::cos(wh)) / std::max(1e-5f, 1 - q); gA[s] = klemm(p - std::sqrt(std::max(0.f, p * p - 1)), 0.f, .94f);
            const float lpPh = std::atan2(gA[s] * std::sin(o), 1 - gA[s] * std::cos(o)), lpAbs = (1 - gA[s]) / std::sqrt(1 - 2 * gA[s] * std::cos(o) + gA[s] * gA[s]); gG[s] = std::min(.99999f, G0 / lpAbs);
            auto ap = [](float wn, float c) { return wn - 2 * std::atan2(c * std::sin(wn), 1 + c * std::cos(wn)); };
            if (!s && std::abs(f / std::max(1.f, dispF) - 1) > .004f) { // Allpass so einstellen, dass ein hoher Teilton seine steife Lage trifft
                dispF = f; const float B = g.B[saitenNr] * std::pow(2.f, bund / 6.f); const int nn = std::max(3, std::min(16, int(.16f * fs / f))); const float wn = o * float(nn) * std::sqrt((1 + B * float(nn * nn)) / (1 + B)), a = gA[0], lpn = std::atan2(a * std::sin(wn), 1 - a * std::cos(wn));
                float lo = -.93f, hi = 0; for (int i = 0; i < 14; ++i) { const float c = .5f * (lo + hi), D = (2 * kPi - 4 * ap(o, c) - lpPh) / o; const float h = wn * D + 4 * ap(wn, c) + lpn - 2 * kPi * float(nn); if (D > 4 && h > 0) hi = c; else lo = c; } dispC = .5f * (lo + hi); }
            rD[s] = klemm((2 * kPi - 4 * ap(o, dispC) - lpPh) / o, 2.f, float(kRing - 8));
        }
        const float per = fs / f; for (int s = 0; s < 2; ++s) { float m = 0; const int P = int(per + .5f); for (int i = 1; i <= P; ++i) m += ring[s][(rpos - i) & (kRing - 1)]; rDc[s] = .3f * m / float(P); }
        const float fz = expo(w.haerte, 900.f, 20000.f) * (.45f + .75f * vel) * (hammer ? .5f : 1.f); zupfK = 1 - std::exp(-2 * kPi * std::min(fz, .4f * fs) / fs);
        norm = 1; spann = 0; n = 0;
    }
    void schrittGitarre(float kraft, float& L, float& R) {      // L: Kraft am Steg, R: Tonabnehmer
        const int M = kRing - 1; const float per = fs / f0; float y[2]; ringPh += 1.f / per; if (ringPh >= 1) ringPh -= 1;
        for (int s = 0; s < 2; ++s) {
            const float d = rD[s]; const int k = int(d); const float t = d - float(k); const float* q = ring[s];
            const float a = q[(rpos - k + 1) & M], b0 = q[(rpos - k) & M], c = q[(rpos - k - 1) & M], e = q[(rpos - k - 2) & M];
            float x = a * (-t * (t - 1) * (t - 2) / 6) + b0 * ((t + 1) * (t - 1) * (t - 2) / 2) + c * (-(t + 1) * t * (t - 2) / 2) + e * ((t + 1) * t * (t - 1) / 6);
            gLp[s] = (1 - gA[s]) * x + gA[s] * gLp[s]; x = gLp[s]; for (int m = 0; m < 4; ++m) { const float v = dispC * x + rAx[s][m] - dispC * rAy[s][m]; rAx[s][m] = x; rAy[s][m] = v; x = v; }
            y[s] = (x - rDc[s]) * gG[s];
        }
        if (brems >= 0) { const float g = .12f + .88f * std::exp(-float(brems) / (.0025f * fs)); y[0] *= g; y[1] *= g; if (++brems > int(per)) brems = -1; } // Plektrum bremst die Saite einen Umlauf lang weich ab
        { const float a = y[0], b0 = y[1]; y[0] = a - .0012f * b0; y[1] = b0 + .0012f * a; }     // Steg verbindet beide Ebenen schwach
        // Ideal gezupfte Saite: die Kraft am Steg ist eine Pulswelle, Pulsbreite = Anschlaglage. Plektrum oder Finger runden sie ab.
        const int ende = int(per); float e = 0, ger = 0; if (zupfPos < ende + 2000) { const float be = hammer ? .5f : klemm(.03f + .47f * zupfOrt * 1.02f, .03f, .5f); if (zupfPos < ende) e = float(zupfPos) < be * per ? 1 - be : -be;
            if (geraeusch > 0 && !hammer) ger = korn(zupfKeim, zupfPos) * std::exp(-float(zupfPos) / (.0022f * fs)) * geraeusch * hitAmp * .30f; ++zupfPos; }
        zupfLp[0] += zupfK * (e - zupfLp[0]); zupfLp[1] += std::min(1.f, 2.2f * zupfK) * (zupfLp[0] - zupfLp[1]); const float an = zupfLp[1] * hitAmp * (hammer ? .30f : 1.f);
        ring[0][rpos] = y[0] + an * .92f + kraft * .3f; ring[1][rpos] = y[1] + an * .42f;
        eAlt += (90.f / fs) * (1.6f * y[0] * y[0] - eAlt);
        const float tp = tonab * per; const int k = int(tp); const float ft = tp - float(k); auto lies = [&](int s) { return ring[s][(rpos - k) & M] * (1 - ft) + ring[s][(rpos - k - 1) & M] * ft; };
        const float a = ring[0][rpos] - lies(0), b0 = ring[1][rpos] - lies(1); R = a + .25f * b0; R += .06f * R * R;     // Magnetfeld ist nicht ganz gerade
        L = y[0] + an * .5f + .30f * y[1] + ger; rpos = (rpos + 1) & M;
    }
    static float korn(uint32_t keim, int i) { uint32_t x = keim + uint32_t(i) * 2654435769u; x ^= x >> 16; x *= 0x85ebca6bu; x ^= x >> 13; x *= 0xc2b2ae35u; x ^= x >> 16; return float(int32_t(x)) * (1.f / 2147483648.f); }
    void schrittSaite(float kraft, float& L, float& R) {
        float y[2]{}; const int M = kRing - 1, an = zweit > .001f ? 2 : 1; const float per = fs / f0;
        ringPh += 1.f / per; if (ringPh >= 1) ringPh -= 1;
        for (int s = 0; s < an; ++s) {
            const float d = rD[s]; const int k = int(d); const float t = d - float(k); const float* q = ring[s];  // Lagrange, 4 Punkte
            const float a = q[(rpos - k + 1) & M], b0 = q[(rpos - k) & M], c = q[(rpos - k - 1) & M], e = q[(rpos - k - 2) & M];
            float x = a * (-t * (t - 1) * (t - 2) / 6) + b0 * ((t + 1) * (t - 1) * (t - 2) / 2) + c * (-(t + 1) * t * (t - 2) / 2) + e * ((t + 1) * t * (t - 1) / 6);
            if (kipp > 0 && z.uni() < kipp) x = -x;                            // Trommel-Variante von Karplus und Strong
            rLp[s] = (1 - rA) * x + rA * rLp[s]; x = rLp[s];
            if (rC < 0) for (int m = 0; m < 4; ++m) { const float v = rC * x + rAx[s][m] - rC * rAy[s][m]; rAx[s][m] = x; rAy[s][m] = v; x = v; }
            y[s] = (x - rDc[s]) * rG;
        }
        if (an == 2) { const float a = y[0], b0 = y[1]; y[0] = a - dreh * b0; y[1] = b0 + dreh * a; }
        const float P = std::max(1.f, per * klemm(zupfOrt, .02f, .5f)); const int ende = int(per + P) + 1;
        for (int s = 0; s < an; ++s) {
            float x = y[s]; if (leben > 0) { x = klemm(x, -1.4f, 1.4f); x += leben * x * (1 - x * x * (1 / (.45f * .45f))); x = klemm(x, -1.4f, 1.4f); }
            if (zupfPos < ende) { float e = zupfPos < int(per) ? korn(zupfKeim, zupfPos) : 0.f; if (zupfPos >= int(P)) e -= korn(zupfKeim, zupfPos - int(P)); zupfNz[s] += nzK * (e - zupfNz[s]); x += zupfNz[s] * hitAmp * .55f / std::pow(nzK, .35f) * (s ? zweit : 1.f); }
            x += kraft * .35f; if (!s && strich > 0 && gehalten) x += std::min(.35f, (90.f + 420.f * strich) / f0) * streichkraft(x, 1.6f);
            ring[s][rpos] = x;
        }
        if (zupfPos < ende) ++zupfPos;
        rpos = (rpos + 1) & M; const float b0 = y[1] * zweit; L = y[0] * (1 + .25f * zweit) * .8f + b0 * .35f; R = y[0] * (1 - .25f * zweit) * .8f + b0;
    }

    // ------------------------------------------------------------ Klang
    void rechne(float* L, float* R, const float* ext, int anz, float restPegel) {
        float bowM = 1e-3f;
        if (strich > 0 && engine != Gedaechtnis) { for (int i = 0; i < n; ++i) bowM += b.we[i] * b.we[i]; bogenK = n < 1 ? 0.f : 4.f * (25.f + 130.f * strich) / fs * float(n) / bowM; haarK = 1.f - std::exp(-2 * kPi * .6f * f0 / fs); }
        if (strich > 0 && engine == Gedaechtnis) { bogenK = 1.2f * (25.f + 130.f * strich) / fs; haarK = 1.f - std::exp(-2 * kPi * .8f * f0 / fs); }
        const int bogenOrt = N > 1 ? std::max(1, std::min(N - 1, int(klemm(ortKette, .03f, .97f) * float(N) + .5f))) : 1;
        for (int t = 0; t < anz; ++t) {
            // Anregung
            float kraft = 0, stoss = 0;
            if (hitPos < hitLen) { stoss = hitAmp * (1.f - std::cos(2 * kPi * (float(hitPos) + .5f) / float(hitLen))) / float(hitLen); ++hitPos; }
            kraft += stoss;
            if (rauschen > 0) { nz += nzK * (z.bi() * 1.732f - nz); if (gehalten) kraft += rauschen * nz; }
            if (engine == Zeitkristall) kraft += z.bi() * 2e-5f;          // Keim, aus dem der Kristall waechst
            const float einl = engine == Gesang && ext ? ext[t] * extern_ * 1.5f : 0.f;   // Talkbox: die Spur geht direkt in den Mund
            if (ext && extern_ > 0 && engine != Gesang) kraft += ext[t] * extern_ * .25f;
            float rest = 0;
            if (restAn) {
                const ObjektModell& o = *oa; const int i = int(restPos);
                if (i + 1 >= o.restLen) restAn = false;
                else { const float x = float(restPos - i); rest = (o.rest[i] + x * (o.rest[i + 1] - o.rest[i])) * restPegel * hitAmp; restPos += double(o.restRate / fs) * double(klemm(f0 / o.grund, .25f, 4.f)); }
            }
            float l = 0, r = 0;
            if (engine == Gedaechtnis) schrittKette(kraft, bogenOrt, l, r);
            else if (engine == Gesang) schrittGesang(kraft, einl, l, r);
            else if (engine == Saite) schrittSaite(kraft - stoss, l, r);
            else if (engine == Klampfe) schrittGitarre(kraft - stoss, l, r);
            else schrittBank(kraft, l, r);
            l = (l + rest) * norm; r = (r + rest) * norm;
            if (!offen) {
                float v3 = l - ic2l, v1 = fa1 * ic1l + fa2 * v3, v2 = ic2l + fa2 * ic1l + fa3 * v3; ic1l = 2 * v1 - ic1l; ic2l = 2 * v2 - ic2l; l = v2;
                v3 = r - ic2r; v1 = fa1 * ic1r + fa2 * v3; v2 = ic2r + fa2 * ic1r + fa3 * v3; ic1r = 2 * v1 - ic1r; ic2r = 2 * v2 - ic2r; r = v2;
            }
            if (zustand == An) { if (phaseEnv == 0) { env += envA * (1.06f - env); if (env >= 1.f) { env = 1; phaseEnv = 1; } } else env += envD * (envS - env); }
            else if (zustand == Aus_kling) env -= envR * env; else env -= (engine == Klampfe ? .0035f : .012f) * env;
            pegel += .002f * (pegelZiel - pegel);
            const float g = env * pegel; l *= g; r *= g;
            laut += .0006f * (std::abs(l) + std::abs(r) - laut);
            L[t] += l; R[t] += r;
        }
        if (!(std::abs(laut) < 1e4f)) { std::memset(static_cast<void*>(&b), 0, sizeof b); for (auto& x : u) x = 0; for (auto& x : v) x = 0; std::memset(fy1, 0, sizeof fy1); std::memset(fy2, 0, sizeof fy2); std::memset(ring, 0, sizeof ring); laut = 0; zustand = Aus; }
        if ((zustand != An && env < 1e-4f) || (zustand == Aus_kling && laut < 2e-6f && hitPos >= hitLen)) zustand = Aus;
    }

    // Selbsterregte Reibung (van der Pol): kleine Bewegung wird angefacht, grosse gebremst.
    // Nachgiebiges Haar daempft die hohen Moden, sodass meist die tiefste gewinnt.
    float streichkraft(float v, float mass) {
        haar += haarK * (v - haar); const float x = haar / (mass * (.10f + .30f * strich));
        return haar * (1.f - std::min(6.f, x * x)) + 2e-4f * z.bi() + .02f * strich * strich * z.bi() * std::min(1.f, std::abs(x));
    }

    void schrittBank(float kraft, float& L, float& R) {
        const int M = (n + 7) & ~7; float m = 1.f;
        if (engine == Zeitkristall) {
            takt += taktInc; if (takt >= 1.f) { takt -= 1.f; halb = !halb; if (bildFaellig && halb) { bildFaellig = false; male(); } }
            // auf halben Hub normiert: kleine beta geben cos, grosse einen schmalen Puls gleicher Hoehe
            const float w = (std::exp(beta * (std::cos(2 * kPi * takt) - 1.f)) - wMittel) * wNorm;
            m = std::max(.02f, 1.f + eps * w);
        } else if (spann > 0) m = 1.f + std::min(1.4f, spann * eAlt);
        if (strich > 0 && gehalten) { float v8[8]{}; for (int i = 0; i < M; i += 8) for (int j = 0; j < 8; ++j) v8[j] += b.we[i + j] * b.p[i + j]; float v = 0; for (float x : v8) v += x;  kraft += bogenK * streichkraft(v, 1.f); }
        float al[8]{}, ar[8]{}, ae[8]{};
        if (engine == Zeitkristall) {
            const float A = wettb * sAlt, B = 1.f - wettb;
            for (int i = 0; i < M; i += 8) for (int j = 0; j < 8; ++j) {
                const int k = i + j; const float s = std::min(b.K[k] * m, 3.6f), q = b.q[k]; float p = b.p[k];
                const float e = (p * p + b.K[k] * q * q) * b.ia[k];
                // Begrenzung skaliert Ort und Tempo gemeinsam: bleibt so bei jeder Staerke stabil und verstimmt nicht
                const float gr = 1.f / (1.f + .5f * b.g[k] * (A + B * e));
                p = (p * b.d[k] - s * q + b.we[k] * kraft) * gr; b.p[k] = p; b.q[k] = q * gr + p;
                al[j] += b.wl[k] * p; ar[j] += b.wr[k] * p; ae[j] += e;
            }
        } else {
            for (int i = 0; i < M; i += 8) for (int j = 0; j < 8; ++j) {
                const int k = i + j; const float s = std::min(b.K[k] * m, 3.6f), q = b.q[k];
                const float p = b.p[k] * b.d[k] - s * q + b.we[k] * kraft; b.p[k] = p; b.q[k] = q + p;
                al[j] += b.wl[k] * p; ar[j] += b.wr[k] * p; ae[j] += .5f * (p * p + b.K[k] * q * q); // Summe beider Energieformen: kaum Welligkeit bei 2f
            }
        }
        float e = 0; for (int j = 0; j < 8; ++j) { L += al[j]; R += ar[j]; e += ae[j]; }
        if (engine == Zeitkristall) sAlt += .02f * (e - sAlt); else eAlt += 110.f / fs * (e * eNorm - eAlt); // langsam: verzoegerte Rueckwirkung im Schwingungstakt wuerde Energie einpumpen
        L *= .5f; R *= .5f;
    }

    void schrittKette(float kraft, int ort, float& L, float& R) {
        // v[1..N-1] innere Massen, u[0]=u[N]=0 fest; Feder i zwischen i und i+1
        const float bw = std::max(1.f, (1.f - haerteKette) * float(N) * .12f); const int w = std::min(int(bw * 2) + 1, N / 2);
        float s[kMaxKette + 2];
        const float Y = streck;
        for (int i = 0; i < N; ++i) {
            float e = u[i + 1] - u[i] - ep[i];
            const float ue = std::max(0.f, std::abs(e) - Y);                 // Fliessen: Ueberschuss wird bleibend
            const float vz = e < 0 ? -1.f : 1.f; ep[i] += .5f * ue * vz; e -= .5f * ue * vz; arbeit[i] += ue * Y;
            s[i] = (e > 0 ? kz[i] : kf[i]) * e;
        }
        float alt = 0;
        for (int i = 1; i < N; ++i) { const float vi = v[i]; const float re = v[i + 1]; v[i] = vi * dK + s[i] - s[i - 1] + sig1 * (alt - 2 * vi + re); alt = vi; }
        if (kraft != 0) for (int i = std::max(1, ort - w); i <= std::min(N - 1, ort + w); ++i) { const float x = float(i - ort) / bw; v[i] += kraft * std::exp(-x * x * 1.5f) * .9f; }
        if (strich > 0 && gehalten) v[ort] += std::min(.7f, bogenK * float(N) * .5f) * streichkraft(v[ort], .5f);
        for (int i = 1; i < N; ++i) u[i] += v[i];
        const float pl = .17f * float(N), pr = .37f * float(N); const int a = int(pl), c = int(pr);
        const float xl = v[a] + (pl - float(a)) * (v[a + 1] - v[a]), xr = v[c] + (pr - float(c)) * (v[c + 1] - v[c]);
        L = .75f * xl + .25f * xr; R = .75f * xr + .25f * xl;
    }

    // Zeitkristall: Aufnahme stets zur selben Taktphase (stroboskopisch), sonst flimmert das Bild
    void bildTakt() { bildUhr += float(kTakt) / fs; if (bildUhr < 1.f / 75.f) return; bildUhr = 0; if (engine == Zeitkristall) bildFaellig = true; else male(); }
    void male() {
        Bild* z_ = bp ? bp->neu() : nullptr; if (!z_) return; Bild& o = *z_;
        o.engine = engine; o.note = float(note); o.takt = takt; o.hub = rissAn ? 1.f : 0.f;
        if (engine == Gedaechtnis) { o.n = kModen; for (int i = 0; i < kModen; ++i) { const float x = float(i) / float(kModen - 1) * float(N); const int k = std::min(N - 1, int(x)); o.q[i] = (u[k] + (x - float(k)) * (u[k + 1] - u[k])) * env; o.x[i] = 0; } }
        else if (engine == Saite || engine == Klampfe) { o.n = kModen; const float per = fs / f0; for (int i = 0; i < kModen; ++i) { const float d = 1.f + std::fmod(ringPh + 1.f - float(i) / kModen, 1.f) * per; o.q[i] = ring[0][(rpos - int(d)) & (kRing - 1)] * env; o.x[i] = ring[1][(rpos - int(d)) & (kRing - 1)] * env * zweit; } }
        else if (engine == Gesang) { o.n = mund::nR; o.takt = offenheit; o.hub = wesen; for (int i = 0; i < mund::nR; ++i) o.q[i] = mund::flaeche(vokal, (float(i) + .5f) / float(mund::nR)); o.x[0] = laut; o.x[1] = vokal; o.x[2] = wesen; }
        else { o.n = n; for (int i = 0; i < n; ++i) { const float s = std::sqrt(b.K[i]); o.q[i] = b.q[i] * s * (engine == Objekt ? b.wl[i] : 1.f) * env; o.x[i] = std::sqrt(b.q[i] * b.q[i] * b.K[i] + b.p[i] * b.p[i]) * (engine == Objekt ? .5f * (b.wl[i] + b.wr[i]) : 1.f) * env; } }
        bp->ab();
    }
};

// ---------------------------------------------------------------- Effekte
struct Hall {                    // 8 Leitungen, Hadamard-Rueckkopplung
    std::vector<float> l[8]; int p[8]{}; float t[8]{}; std::vector<float> dif[4]; int dp[4]{}; float fs = 48000, mod = 0;
    void bereit(float f) { fs = f; const float ms[] = {31.7f, 37.1f, 43.3f, 50.9f, 58.1f, 66.7f, 74.9f, 83.3f}; for (int i = 0; i < 8; ++i) { l[i].assign(size_t(ms[i] * f / 1000) + 40, 0.f); p[i] = 0; t[i] = 0; } const float dm[] = {4.7f, 7.3f, 11.9f, 17.1f}; for (int i = 0; i < 4; ++i) { dif[i].assign(size_t(dm[i] * f / 1000), 0.f); dp[i] = 0; } }
    void rechne(float x, float g, float& L, float& R) {
        for (int i = 0; i < 4; ++i) { auto& d = dif[i]; const float y = d[size_t(dp[i])]; const float v = x - .65f * y; d[size_t(dp[i])] = v; x = y + .65f * v; if (++dp[i] >= int(d.size())) dp[i] = 0; }
        mod += .7f / fs; if (mod > 1) mod -= 1; const float mo = 8.f + 7.f * std::sin(2 * kPi * mod);
        float a[8]; for (int i = 0; i < 8; ++i) { const int S = int(l[i].size()); const float m = (i & 1) ? mo : 16.f - mo; const int k = int(m); const float f = m - float(k); int i0 = p[i] + k; if (i0 >= S) i0 -= S; int i1 = i0 + 1; if (i1 >= S) i1 -= S; const float y = l[i][size_t(i0)] * (1 - f) + l[i][size_t(i1)] * f; t[i] += .42f * (y - t[i]); a[i] = t[i]; }
        L = a[0] - a[2] + a[4] - a[6]; R = a[1] - a[3] + a[5] - a[7];
        for (int h = 1; h < 8; h <<= 1) for (int i = 0; i < 8; ++i) if (!(i & h)) { const float u = a[i], v = a[i | h]; a[i] = u + v; a[i | h] = u - v; }
        for (int i = 0; i < 8; ++i) { l[i][size_t(p[i])] = x * ((i & 2) ? -.35f : .35f) + a[i] * .35355f * g; if (++p[i] >= int(l[i].size())) p[i] = 0; }
    }
};

// ---------------------------------------------------------------- Synthesizer
struct Zerrer { // Drive in der Effektkette
    Bq auf[2][2], ab[2][2], tief[2], hoch[2]; float fs = 48000, dAlt = -1;
    void bereit(float f) { fs = f; dAlt = -1; const float q[2] = {.5412f, 1.3066f}; for (int c = 0; c < 2; ++c) { hoch[c].hoch(70, .6f, fs); for (int i = 0; i < 2; ++i) { auf[c][i].tief(.40f * fs, q[i], 4 * fs); ab[c][i].tief(.40f * fs, q[i], 4 * fs); } for (Bq* b : {&auf[c][0], &auf[c][1], &ab[c][0], &ab[c][1], &tief[c], &hoch[c]}) b->leer(); } }
    void rechne(float& l, float& r, float d) {
        if (std::abs(d - dAlt) > .003f) { dAlt = d; for (auto& t : tief) t.tief(15000 - 9000 * std::min(1.f, d * 1.2f), .6f, fs); }
        const float g = 1 + d * d * 22, aus = (1 + .6f * d) / std::pow(g, .55f), mix = std::min(1.f, d * 8); float* p[2] = {&l, &r};
        for (int c = 0; c < 2; ++c) { const float roh_ = *p[c], h = hoch[c](roh_); float y = 0; for (int u = 0; u < 4; ++u) { float v = u ? 0.f : 4 * h * g; for (auto& q : auf[c]) v = q(v); v = Verstaerker::triode(v, .8f); for (auto& q : ab[c]) v = q(v); y = v; } y = tief[c](y) * aus; *p[c] = roh_ + mix * (y - roh_); }
    }
};

struct Synth {
    Zerrer zerrer;
    static constexpr int kStimmen = 20;              // 16 spielbar, Rest fuer kurze Ueberblendungen
    Stimme st[kStimmen]; Material material; ObjektModell objekt[kObjekte]; BildPuffer bild;
    std::atomic<float> pegelL{0}, pegelR{0}; std::atomic<int> aktive{0};
    float fs = 48000; uint32_t zeit = 0; float letzterTon = 60, bend = 0, rad = 0; bool pedal = false; bool pedalNote[128]{}; bool unten[128]{};
    float lfoPhase[kLfo]{}, lfoWert[kLfo]{}, lfoSprung[kLfo]{}, lfoAlt[kLfo]{}, lfoPlus[kLfo]{}; std::array<std::atomic<float>, kKurve> kurve[kLfo]; std::atomic<float> lfoAnzeige[kLfo]{}, lfoOrt[kLfo]{}; Zufall z; int rest = 0; Werte w, roh; float tonPlus = 0, lautPlus = 1;
    Hall hall; std::vector<float> dl, dr; int dpos = 0; float dzeit = 0, dtl = 0, dtr = 0, hallMix = 0, delayMix = 0, driveG = 0, lautG = .5f; int heilZeile = 0;
    int stapel[128]{}, stapelN = 0;                  // gehaltene Tasten fuer den Mono-Modus
    float hpxl = 0, hpyl = 0, hpxr = 0, hpyr = 0;

    void kurvenNeu() { for (auto& k : kurve) for (int i = 0; i < kKurve; ++i) k[size_t(i)].store(std::sin(2 * kPi * float(i) / kKurve)); }
    Synth() { kurvenNeu(); mund::tabelle(); for (int i = 0; i < kObjekte; ++i) werksobjekt(objekt[i], std::min(i, 4)); for (auto& s : st) { s.mat = &material; s.bp = &bild; } }
    void bereit(float f) { fs = f; for (auto& s : st) { s.fs = f; s.zustand = Stimme::Aus; } hall.bereit(f); korpus.bereit(f); zerrer.bereit(f); dl.assign(size_t(f * 4.2f) + 8, 0.f); dr = dl; dpos = 0; dzeit = 0; rest = 0; stapelN = 0; planN = 0; sammel = -1; std::memset(halt, 0, sizeof halt); std::memset(klingt, 0, sizeof klingt); std::memset(unten, 0, sizeof unten); std::memset(pedalNote, 0, sizeof pedalNote); }

    // ------------------------------------------------------------ Gitarre
    GitarrenKoerper korpus; int festeSaite = -1, letzterBund[kSaiten]{}; float hand = 2; std::atomic<int> bundAnzeige[kSaiten]{}; std::atomic<float> saitenLaut[kSaiten]{};
    int waehleSaite(int nt) { // freie Saite nahe der Hand; tiefe Toene unter E gehen auf die tiefste Saite
        int best = 0; float bk = 1e9f; for (int s = 0; s < kSaiten; ++s) { const int b = nt - stimmung[s]; if (b < 0 && s > 0) continue; bool frei = true; for (auto& v : st) if (v.aktiv() && v.engine == Klampfe && v.gehalten && v.saitenNr == s && v.note != nt) frei = false; const float k = (b == 0 ? 1.5f : std::abs(float(b) - hand)) + .25f * float(std::abs(b)) + (b > 19 ? 50.f : 0.f) + (frei ? 0.f : 100.f); if (k < bk) { bk = k; best = s; } }
        const int b = nt - stimmung[best]; if (b > 0) hand += .35f * (klemm(float(b), 1.f, 14.f) - hand); return best;
    }
    void an(int nt, float v) {
        if (nt < 0 || nt > 127) return; ++zeit; for (int i = 0; i < kLfo; ++i) if (roh.lfo[i].neu) { lfoPhase[i] = 0; wuerfeln(i); }
        unten[nt] = true; pedalNote[nt] = false;
        const auto* a = &objekt[std::max(0, std::min(kObjekte - 1, w.objA))]; const auto* bb = &objekt[std::max(0, std::min(kObjekte - 1, w.objB))];
        for (int i = 0; i < stapelN; ++i) if (stapel[i] == nt) { for (int j = i; j + 1 < stapelN; ++j) stapel[j] = stapel[j + 1]; --stapelN; break; }
        if (stapelN < 128) stapel[stapelN++] = nt;
        const int maxSt = std::max(1, std::min(16, w.stimmen));
        // Gleiche Taste noch am Klingen: denselben Koerper erneut anschlagen
        for (auto& s : st) if (s.aktiv() && s.zustand != Stimme::Schnell && s.engine == w.engine && (s.note == nt || (maxSt == 1 && (w.gleiten > 0 || w.engine == Klampfe) && s.gehalten && w.engine != Gedaechtnis))) { s.starte(nt, v, w, letzterTon, a, bb, zeit, true); letzterTon = float(nt); return; }
        int saite_ = 0;
        if (w.engine == Klampfe) { // eine Saite kann nur einen Ton
            saite_ = festeSaite >= 0 ? festeSaite : waehleSaite(nt); for (auto& s : st) if (s.aktiv() && s.engine == Klampfe && s.saitenNr == saite_) s.abwuergen(); const int b = nt - stimmung[saite_];
            if (const int d = std::abs(b - letzterBund[saite_]); d > 0 && saite_ < 3 && w.modell != 0 && b > 0 && letzterBund[saite_] > 0 && w.r[Klampfe][5] > 0) korpus.quietsche(.05f * w.r[Klampfe][5] * std::min(1.f, .3f + .1f * float(d)), 1400.f + 220.f * float(b)); letzterBund[saite_] = b; }
        int belegt = 0; for (auto& s : st) if (s.aktiv() && s.zustand != Stimme::Schnell) ++belegt;
        while (belegt >= maxSt) { Stimme* o = nullptr; for (auto& s : st) if (s.aktiv() && s.zustand != Stimme::Schnell && (!o || (!s.gehalten && o->gehalten) || (s.gehalten == o->gehalten && s.alter < o->alter))) o = &s; if (!o) break; o->abwuergen(); --belegt; }
        Stimme* f = nullptr; for (auto& s : st) if (!s.aktiv()) { f = &s; break; }
        if (!f) for (auto& s : st) if (s.zustand == Stimme::Schnell && (!f || s.env < f->env)) f = &s;
        if (!f) return; f->saitenNr = saite_; f->modell = std::max(0, std::min(kGitarren - 1, w.modell));
        f->starte(nt, v, w, letzterTon, a, bb, zeit, false); letzterTon = float(nt);
    }
    void ab(int nt) {
        if (nt < 0 || nt > 127) return; unten[nt] = false;
        for (int i = 0; i < stapelN; ++i) if (stapel[i] == nt) { for (int j = i; j + 1 < stapelN; ++j) stapel[j] = stapel[j + 1]; --stapelN; break; }
        if (pedal) { pedalNote[nt] = true; return; }
        for (auto& s : st) if (s.note == nt && s.gehalten) {
            if (w.stimmen == 1 && (w.gleiten > 0 || s.engine == Klampfe) && stapelN > 0) { s.note = stapel[stapelN - 1]; s.zielTon = float(s.note); letzterTon = s.zielTon; } else s.loslassen();
        }
    }
    // ------------------------------------------------------------ Strumming
    // Tasten kommen nie ganz gleichzeitig: 20 ms sammeln, dann den Griff bilden und die Saiten nacheinander anschlagen.
    static constexpr float kSammeln = .020f;
    struct Schlag { int art = 0, note = 0; float vel = 0; int in = 0; }; // art 0 anschlagen, 1 abdaempfen
    float halt[128]{}; bool klingt[128]{}; Schlag plan[48]; int planN = 0, sammel = -1; bool frischerGriff = false, aufwaerts = false; double sechz = 0; int schritt = -9; float liedRest = 0;
    int griffNoten[16]{}, griffN = 0; std::atomic<int> griffAnzeige[kSaiten]{}; std::atomic<uint32_t> griffZaehler{0}; std::atomic<float> saitenBlitz[kSaiten]{};
    bool strumAn() const { return roh.strum > 0 && (roh.engine == Saite || roh.engine == Klampfe); }
    int haltN() const { int n = 0; for (float h : halt) n += h > 0; return n; }
    void tasteAn(int nt, float v) { if (nt < 0 || nt > 127) return; if (!strumAn()) { an(nt, v); return; } if (haltN() == 0) frischerGriff = true; halt[nt] = std::max(.01f, v); if (sammel < 0) sammel = int(kSammeln * fs); }
    void tasteAb(int nt) {
        if (nt < 0 || nt > 127) return; if (halt[nt] <= 0) { ab(nt); return; } halt[nt] = 0;
        if (haltN() == 0) { strumLoesen(); return; }
        bildeGriff();                                    // Rest des Akkords klingt weiter, nichts wird neu angeschlagen
    }
    void strumLoesen() { planN = 0; sammel = -1; schritt = -9; griffN = 0; for (int i = 0; i < 128; ++i) { halt[i] = 0; if (klingt[i]) { klingt[i] = false; ab(i); } } }
    void bildeGriff() {
        int t[16], n = 0; for (int i = 0; i < 128 && n < 16; ++i) if (halt[i] > 0) t[n++] = i;
        int b[kSaiten]; griffN = 0;
        if (roh.strumGriff == 2 && n > 0) { int g = t[0]; while (g < 40) g += 12; while (g > 51) g -= 12; const int s0 = g <= 47 ? 0 : 1, f = g - stimmung[s0]; for (int s = 0; s < kSaiten; ++s) { b[s] = s == s0 ? f : s == s0 + 1 || s == s0 + 2 ? f + 2 : -1; griffAnzeige[s].store(b[s]); if (b[s] >= 0) griffNoten[griffN++] = stimmung[s] + b[s]; } }
        else if (roh.strumGriff == 1 && gitarrenGriff(t, n, b)) { for (int s = 0; s < kSaiten; ++s) { griffAnzeige[s].store(b[s]); if (b[s] >= 0) griffNoten[griffN++] = stimmung[s] + b[s]; } }
        else { for (auto& a : griffAnzeige) a.store(-2); for (int i = 0; i < n; ++i) griffNoten[griffN++] = t[i]; }
        std::sort(griffNoten, griffNoten + griffN); griffN = int(std::unique(griffNoten, griffNoten + griffN) - griffNoten); griffZaehler.fetch_add(1);
        for (int i = 0; i < 128; ++i) if (klingt[i] && std::find(griffNoten, griffNoten + griffN, i) == griffNoten + griffN) { klingt[i] = false; ab(i); }
        for (int i = 0; i < planN;) if (std::find(griffNoten, griffNoten + griffN, plan[i].note) == griffNoten + griffN) plan[i] = plan[--planN]; else ++i;
    }
    void planen(int art, int note, float vel, float sek) { if (planN < 48) plan[planN++] = {art, note, vel, int(sek * fs)}; }
    void schlage(char c, bool nurNeue) {
        float v = 0; int hn = 0; for (float h : halt) if (h > 0) { v += h; ++hn; } if (!hn || !griffN) return; v /= float(hn);
        int l[16], n = 0; const bool auf = c == 'U' || c == 'u';
        if (c == 'b') l[n++] = griffNoten[0]; else if (c >= '1' && c <= '3') l[n++] = griffNoten[std::max(0, griffN - (c - '0'))];
        else for (int i = 0; i < griffN; ++i) { if (auf && roh.strum > kStrumEinzeln && griffN > 4 && i < griffN - 4) continue; if (!nurNeue || !klingt[griffNoten[i]]) l[n++] = griffNoten[i]; } // im Muster trifft der Aufschlag nur die hohen Saiten
        if (auf) std::reverse(l, l + n);
        const float sechzehntel = float(15.0 / std::max(20.0, roh.bpm)); float Z = wert::strumZeit(roh.strumZeit); if (roh.strum > kStrumEinzeln) Z = std::min(Z, .85f * sechzehntel * (c == 'x' ? .5f : 1.f));
        v *= c == 'd' || c == 'u' ? .68f : c == 'x' ? .6f : c == 'U' ? .88f : 1.f;
        for (int i = 0; i < n; ++i) { const float t = n > 1 ? float(i) / float(std::max(n - 1, 3)) : 0.f, zeit_ = Z * std::pow(t, .9f) * (1 + .07f * z.bi()); planen(0, l[i], klemm(v * (1.02f - .16f * t) * (1 + .07f * z.bi()), .02f, 1.f), zeit_); if (c == 'x') planen(1, l[i], 0, zeit_); if (c == 's') planen(1, l[i], 0, zeit_ + .9f * sechzehntel); }
    }
    void strumTakt() {
        liedRest -= float(kTakt) / fs; const bool lauf = haltN() > 0; const char* m = strumMuster(roh.strum);
        if (lauf && !strumAn()) { strumLoesen(); return; }
        const double jeTakt = std::max(20.0, roh.bpm) / 15.0 * kTakt / fs, verz = kSammeln * std::max(20.0, roh.bpm) / 15.0; sechz += jeTakt;
        if (sammel >= 0 && (sammel -= kTakt) < 0) {
            sammel = -1; bildeGriff();
            if (!m) { char c = roh.strum == 2 ? 'U' : 'D'; if (roh.strum == 3) { c = aufwaerts ? 'U' : 'D'; aufwaerts = !aufwaerts; } schlage(c, true); }
            else if (liedRest <= 0) { if (frischerGriff) { sechz = verz; schritt = -9; } }
            else { const double x = sechz - verz; if ((x - std::floor(x)) * 15.0 / std::max(20.0, roh.bpm) < .07) schritt = -9; } // knapp nach dem Schlag gegriffen: noch mitnehmen
            frischerGriff = false;
        }
        if (m && lauf && sammel < 0) { const int s = int(std::floor(sechz - verz)); if (s != schritt && s != schritt - 1) { schritt = s; const char c = m[((s % 16) + 16) % 16]; if (c != '-') { planN = 0; schlage(c, false); } } }
        for (int i = 0; i < planN;) { if ((plan[i].in -= kTakt) >= 0) { ++i; continue; } const Schlag q = plan[i]; bool warten = false;
            if (q.art == 0) { for (int s = 0; s < kSaiten; ++s) { const int b = griffAnzeige[s].load(); if (b >= 0 && stimmung[s] + b == q.note) festeSaite = s; } an(q.note, q.vel); festeSaite = -1; klingt[q.note] = true; for (int s = 0; s < kSaiten; ++s) { const int b = griffAnzeige[s].load(); if (b >= 0 && stimmung[s] + b == q.note) saitenBlitz[s].store(q.vel); } }
            else { for (int j = 0; j < planN; ++j) warten |= j != i && plan[j].art == 0 && plan[j].note == q.note && plan[j].in < 0; if (!warten) for (auto& s : st) if (s.aktiv() && s.note == q.note) s.matt = true; }
            if (warten) { ++i; continue; } plan[i] = plan[--planN]; }
    }

    void setzePedal(bool p) { pedal = p; if (!p) for (int i = 0; i < 128; ++i) if (pedalNote[i]) { pedalNote[i] = false; if (!unten[i]) for (auto& s : st) if (s.note == i && s.gehalten) s.loslassen(); } }
    void alleAus(bool sofort) { strumLoesen(); stapelN = 0; pedal = false; std::memset(unten, 0, sizeof unten); std::memset(pedalNote, 0, sizeof pedalNote); for (auto& s : st) if (s.aktiv()) { if (sofort) s.abwuergen(); else s.loslassen(); } }

    void ziel(int zi, float m) {
        if (zi >= 1 && zi <= 6) { const bool b = bipolar(w.engine, zi - 1); float& x = w.r[w.engine][zi - 1]; x = klemm(x + m * (b ? 1.f : .5f), b ? -1.f : 0.f, 1.f); }
        else if (zi == 10) tonPlus += 12.f * m * std::abs(m);
        else if (zi == 11) lautPlus *= klemm(1.f + m, 0.f, 2.f);
        else if (zi >= 35 && zi < 35 + kLfo) lfoPlus[zi - 35] += .5f * m;
        else if (zi >= 7 && zi < 35) { const auto& t = zielInfo(zi); float& x = w.*t.m; x = klemm(x + m * t.hub, t.lo, 1.f); }
    }
    // Songposition in Vierteln: haelt synchronisierte LFOs fest am Takt
    void lied(double viertel) {
        sechz = viertel * 4; liedRest = .4f;
        for (int i = 0; i < kLfo; ++i) if (const float l = lfoViertel(roh.lfo[i].sync); l > 0) { const double x = viertel / double(l); const float p = float(x - std::floor(x)); if (p + .5f < lfoPhase[i]) wuerfeln(i); lfoPhase[i] = p; }
    }
    void wuerfeln(int i) { lfoAlt[i] = lfoSprung[i]; lfoSprung[i] = z.bi(); }
    float schwing[3]{};
    void makros(bool vor) {
        auto zu = [](float& x, float ziel, float m) { x += m * (ziel - x); };
        auto plus = [](float& x, float m, float lo = 0.f) { x = klemm(x + m, lo, 1.f); };
        float* r = w.r[w.engine]; const float ve = std::max(0.f, -w.charakter), fr = std::max(0.f, w.charakter);
        // vertraut: Teiltoene harmonisch, Material heil, keine Spruenge. fremd: das Gegenteil
        switch (w.engine) {
        case Zeitkristall: zu(r[2], 0, ve); zu(r[3], .1f, .5f * ve); zu(r[0], .6f, .6f * ve); r[4] = ve > .6f ? 0.f : r[4] * (1 - ve); zu(r[2], .78f, .8f * fr); zu(r[4], .56f, fr); zu(r[5], r[5] < 0 ? -.2917f : .2917f, fr); break;
        case Gedaechtnis: zu(r[0], .95f, ve); zu(r[3], 0, ve); zu(r[4], 0, ve); w.matAnteil = 1 - ve; zu(r[0], .25f, .8f * fr); zu(r[3], .9f, fr); zu(r[4], .65f, fr); break;
        case Objekt: w.objHarm = ve; zu(r[2], 0, ve); zu(r[2], r[2] < 0 ? -.75f : .75f, fr); zu(r[4], .7f, fr); break;
        case Klampfe: zu(r[0], .15f, .7f * ve); zu(r[4], 0, .7f * ve); zu(r[4], .8f, fr); zu(r[3], 1, fr); break;
        case Saite: zu(r[0], .45f, .8f * ve); zu(r[2], 0, ve); zu(r[5], 0, ve); zu(r[1], .85f, fr); zu(r[0], .95f, .7f * fr); zu(r[5], .8f, fr); break;
        case Gesang: zu(r[1], 0, ve); zu(r[5], 0, ve); zu(r[1], r[1] < 0 ? -.9f : .85f, fr); zu(r[5], .5f, fr); break;
        default: zu(r[3], 1, ve); zu(r[5], 0, ve); zu(r[3], 0, fr); zu(r[0], .85f, .7f * fr); zu(r[1], -.8f, fr); zu(r[4], .5f, fr); break;
        }
        plus(w.hell, .45f * w.farbe); plus(w.haerte, .3f * w.farbe); if (w.farbe < 0) plus(w.cut, .42f * w.farbe);
        plus(w.abkling, .35f * w.laenge); plus(w.rel, .3f * w.laenge); if (w.laenge < 0) { zu(w.s, 0, -w.laenge); zu(w.d, .32f, -w.laenge); }
        if (w.raum < 0) { w.hall *= 1 + w.raum; w.delay *= 1 + w.raum; } else { zu(w.hall, .8f, w.raum); zu(w.hallGroesse, .9f, w.raum); zu(w.delay, .4f, .6f * w.raum); }
        const float tempo[3] = {.21f, .34f, 5.2f}; for (int i = 0; i < 3; ++i) { if (vor) schwing[i] += tempo[i] * float(kTakt) / fs; if (schwing[i] >= 1) schwing[i] -= 1; }
        if (const float b = w.bewegung; b > 0) {
            const float s1 = b * std::sin(2 * kPi * schwing[0]), s2 = b * std::sin(2 * kPi * schwing[1]); plus(w.ort, .28f * s1); tonPlus += .14f * b * std::sin(2 * kPi * schwing[2]);
            switch (w.engine) { case Klampfe: break; case Saite: plus(r[5], .45f * b); plus(w.hell, .2f * s2); break; case Gesang: plus(r[0], .32f * s2); break; case Zeitkristall: plus(r[1], .28f * s2); break; case Gedaechtnis: plus(w.hell, .25f * s2); break; case Objekt: plus(r[2], .16f * s2 * (1 - ve), -1.f); plus(r[0], .4f * s1, -1.f); break; default: plus(r[1], .5f * s2, -1.f); plus(r[2], .35f * b); break; }
        }
    }
    void takten(bool vor = true) {        // vor=false: nur Werte uebernehmen, Zeit steht
        w = roh; w.engine = std::max(0, std::min(int(kEngines) - 1, w.engine)); tonPlus = bend * roh.bend; lautPlus = std::pow(10.f, roh.trim * 1.5f); // trim: +-30 dB
        float plus[kLfo]; for (int i = 0; i < kLfo; ++i) { plus[i] = lfoPlus[i]; lfoPlus[i] = 0; }
        for (int i = 0; i < kLfo; ++i) {
            const auto& l = roh.lfo[i]; const float vi = lfoViertel(l.sync);
            if (vor) lfoPhase[i] += (vi > 0 ? float(std::max(20.0, roh.bpm) / 60.0) / vi : wert::lfo(klemm(l.tempo + plus[i], 0.f, 1.f))) * float(kTakt) / fs;
            if (lfoPhase[i] >= 1) { lfoPhase[i] -= std::floor(lfoPhase[i]); wuerfeln(i); }
            const float p = lfoPhase[i], s = p * p * (3 - 2 * p); lfoWert[i] = l.form == 4 ? lfoSprung[i] : l.form == 5 ? lfoAlt[i] + s * (lfoSprung[i] - lfoAlt[i]) : lfoForm(l.form, p, kurve[i].data());
            lfoAnzeige[i].store(lfoWert[i], std::memory_order_relaxed); lfoOrt[i].store(p, std::memory_order_relaxed);
        }
        // Die einfachen Regler (30..34) zuerst, weil sie selbst wieder andere Werte verschieben
        for (int runde = 0; runde < 2; ++runde) {
            auto dran = [&](int zi, float m) { if (zi > 0 && m != 0 && (zi >= 30 && zi < 35) == (runde == 0)) ziel(zi, m); };
            for (int i = 0; i < kLfo; ++i) { const auto& l = roh.lfo[i]; dran(l.ziel, lfoWert[i] * l.tiefe); dran(l.ziel2, lfoWert[i] * l.tiefe2); }
            dran(roh.radZiel, rad * roh.radTiefe * 2.f); if (runde == 0) makros(vor);
        }
        if (!vor) return;
        Stimme* neu = nullptr;
        for (auto& s : st) if (s.aktiv()) { s.regler(w, tonPlus, false); s.verschleiss(w); if (!neu || s.alter > neu->alter) neu = &s; }
        if (neu) neu->bildTakt();
        if (w.engine == Klampfe) for (int i = 0; i < kSaiten; ++i) { int b = -1; float l = 0; for (auto& s : st) if (s.aktiv() && s.engine == Klampfe && s.saitenNr == i) { l = std::max(l, s.laut); if (s.gehalten) b = s.note - stimmung[i]; } korpus.besetzt[i] = l > 0 && b >= 0; bundAnzeige[i].store(b, std::memory_order_relaxed); saitenLaut[i].store(l, std::memory_order_relaxed); }
        // Heilung: eine Zeile pro Takt
        const float h = roh.r[1][2]; if (h > .001f && !roh.frost) { const float k = std::exp(-h * h * h * 1.5f * float(kTakt * kZeilen) / fs); for (int s = 0; s < kSpalten; ++s) { const float v = material.lies(heilZeile, s); if (v > 0) material.setze(heilZeile, s, v < 1e-4f ? 0.f : v * k); } }
        heilZeile = (heilZeile + 1) % kZeilen;
    }

    void rechne(float* L, float* R, const float* ext, int anz) {
        std::memset(L, 0, sizeof(float) * size_t(anz)); std::memset(R, 0, sizeof(float) * size_t(anz));
        int t = 0;
        while (t < anz) {
            if (rest <= 0) { takten(); strumTakt(); rest = kTakt; }
            const int k = std::min(rest, anz - t);
            float gs[kTakt]{}, gt[kTakt]{}; bool git = korpus.aktiv;
            for (auto& s : st) if (s.aktiv()) { const bool g = s.engine == Klampfe; git |= g; s.rechne(g ? gs : L + t, g ? gt : R + t, ext ? ext + t : nullptr, k, w.r[Objekt][5] * 1.6f); }
            if (git) { const float* q = w.r[Klampfe]; korpus.stelle(std::max(0, std::min(kGitarren - 1, w.modell)), q[2]); korpus.rechne(gs, gt, L + t, R + t, k, q[3], q[4]); }
            for (int i = t; i < t + k; ++i) effekte(L[i], R[i]);
            t += k; rest -= k;
        }
        float a = 0, b = 0; for (int i = 0; i < anz; ++i) { a = std::max(a, std::abs(L[i])); b = std::max(b, std::abs(R[i])); }
        const float f = std::exp(-float(anz) / (.18f * fs)); pegelL.store(std::max(a, pegelL.load(std::memory_order_relaxed) * f), std::memory_order_relaxed); pegelR.store(std::max(b, pegelR.load(std::memory_order_relaxed) * f), std::memory_order_relaxed);
        int c = 0; for (auto& s : st) if (s.aktiv()) ++c; aktive.store(c, std::memory_order_relaxed);
    }
    static float weich(float x) { const float a = std::abs(x); return a < .7f ? x : (x < 0 ? -1.f : 1.f) * (.7f + .29f * (1.f - std::exp(-(a - .7f) / .29f))); }
    static float satt(float x) { x = klemm(x, -3.f, 3.f); return x * (27 + x * x) / (27 + 9 * x * x); }
    void effekte(float& l, float& r) {
        driveG += .0005f * (w.drive - driveG); lautG += .0005f * (w.laut * w.laut * lautPlus - lautG); hallMix += .0005f * (w.hall - hallMix); delayMix += .0005f * (w.delay - delayMix);
        l = klemm(l * .5f, -8.f, 8.f); r = klemm(r * .5f, -8.f, 8.f);
        if (driveG > .0005f) zerrer.rechne(l, r, driveG);
        // Gleichanteil entfernen (entsteht durch bleibende Verformung)
        const float hc = 1.f - 50.f / fs; float x = l; hpyl = x - hpxl + hc * hpyl; hpxl = x; l = hpyl; x = r; hpyr = x - hpxr + hc * hpyr; hpxr = x; r = hpyr;
        const int S = int(dl.size());
        const float zz = klemm(float(60.0 / std::max(20.0, w.bpm)) * wert::delayTeil(w.delayZeit) * fs, 32.f, float(S - 4)); if (dzeit <= 0) dzeit = zz; dzeit += .00012f * (zz - dzeit);
        float pos = float(dpos) - dzeit; if (pos < 0) pos += float(S); const int i0 = std::min(S - 1, int(pos)), i1 = i0 + 1 >= S ? 0 : i0 + 1; const float f = pos - float(i0);
        const float el = dl[size_t(i0)] * (1 - f) + dl[size_t(i1)] * f, er = dr[size_t(i0)] * (1 - f) + dr[size_t(i1)] * f;
        dtl += .45f * (el - dtl); dtr += .45f * (er - dtr); const float fb = .93f * w.delayFb;
        dl[size_t(dpos)] = satt(.6f * (l + r) + dtr * fb); dr[size_t(dpos)] = satt(dtl); if (++dpos >= S) dpos = 0;   // Pingpong
        l += delayMix * el; r += delayMix * er;
        float hl, hr; hall.rechne(.5f * (l + r), .70f + .285f * w.hallGroesse, hl, hr); l = l * (1 - .5f * hallMix) + hl * hallMix * .75f; r = r * (1 - .5f * hallMix) + hr * hallMix * .75f;
        l = weich(l * lautG * 2.2f); r = weich(r * lautG * 2.2f);
        if (!(std::abs(l) < 10.f) || !(std::abs(r) < 10.f)) { l = r = 0; hall.bereit(fs); std::fill(dl.begin(), dl.end(), 0.f); std::fill(dr.begin(), dr.end(), 0.f); hpxl = hpyl = hpxr = hpyr = dtl = dtr = 0; }
    }
};

} // namespace scope
