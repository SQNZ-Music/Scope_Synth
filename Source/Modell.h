// Scope Synth - Datenmodelle: Parameter, Material-Gedaechtnis, schwingende Objekte
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

namespace scope {

constexpr float kPi = 3.14159265358979f;
constexpr int kModen = 96;       // Moden je Stimme
constexpr int kMaxKette = 168;   // Massen je Stimme (Gedaechtnis)
constexpr int kZeilen = 64, kSpalten = 64; // Material-Landkarte: Tonhoehe x Ort
constexpr int kObjModen = 64, kObjekte = 6, kRestLen = 16384;

enum Engine { Zeitkristall, Gedaechtnis, Objekt, Geometrie, Gesang, Saite, Klampfe, kEngines };
constexpr int kLfo = 6, kKurve = 32, kRing = 16384;

inline float klemm(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

struct Zufall {
    uint32_t s = 0x9E3779B9u;
    uint32_t naechste() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float bi() { return float(int32_t(naechste())) * (1.f / 2147483648.f); }
    float uni() { return float(naechste() >> 8) * (1.f / 16777216.f); }
};

// Alle Regler 0..1, bipolare Regler -1..1
struct Werte {
    int engine = 0, objA = 0, objB = 1;
    bool frost = false;
    float r[kEngines][6]{};                       // sechs Regler je Engine
    float schlag = .8f, haerte = .5f, rauschen = 0, strich = 0, extern_ = 0, ort = .2f;
    float abkling = .5f, hell = .6f;
    float a = 0, d = .5f, s = 1, rel = .4f;
    float cut = 1, reso = 0, filtHuelle = 0;
    struct Lfo { float tempo = .3f, tiefe = 0, tiefe2 = 0; int ziel = 0, ziel2 = 0, form = 0, sync = 0; bool neu = false; } lfo[kLfo];
    int radZiel = 1; float radTiefe = 0;
    float gleiten = 0; int stimmen = 8; float bend = 2;
    float drive = 0, delay = 0, delayFb = .4f, hall = 0, hallGroesse = .6f, laut = .7f;
    int delayZeit = 5;
    int modell = 1, strum = 0, strumGriff = 1; float strumZeit = .4f;
    double bpm = 120;
    // Einfache Regler: verschieben die uebrigen Werte, ohne sie zu ueberschreiben
    float charakter = 0, farbe = 0, laenge = 0, bewegung = 0, raum = 0, trim = 0;
    float objHarm = 0, matAnteil = 1;       // nur intern, von charakter gesetzt
};

// Gemeinsames Material fuer die Gedaechtnis-Engine: 0 = neu, 1 = zerstoert.
// Audio-Thread schreibt, Oberflaeche liest und verletzt; daher atomare Zellen.
struct Material {
    std::array<std::atomic<float>, kZeilen * kSpalten> zelle{};
    Material() { neu(); }
    void neu() { for (auto& z : zelle) z.store(0.f, std::memory_order_relaxed); }
    float lies(int z, int s) const { return zelle[size_t(z * kSpalten + s)].load(std::memory_order_relaxed); }
    void setze(int z, int s, float v) { zelle[size_t(z * kSpalten + s)].store(klemm(v, 0.f, 1.f), std::memory_order_relaxed); }
    void verletze(float zeile, float spalte, float staerke, float rz, float rs) {
        const int z0 = std::max(0, int(zeile - 3 * rz)), z1 = std::min(kZeilen - 1, int(zeile + 3 * rz) + 1);
        const int s0 = std::max(0, int(spalte - 3 * rs)), s1 = std::min(kSpalten - 1, int(spalte + 3 * rs) + 1);
        for (int z = z0; z <= z1; ++z)
            for (int s = s0; s <= s1; ++s) {
                const float a = (float(z) - zeile) / rz, b = (float(s) - spalte) / rs;
                const float g = staerke * std::exp(-.5f * (a * a + b * b));
                if (g > 1e-5f) { const float v = lies(z, s); setze(z, s, v + g * (1.f - v)); }
            }
    }
    // Schlagartig altern: zufaellige Narben und feine Risse quer ueber alle Tonhoehen
    void altern(uint32_t keim, float menge) {
        Zufall r; r.s = keim ? keim : 1u;
        for (int i = 0; i < 9; ++i) r.naechste();
        const int n = int(3 + menge * 22);
        for (int i = 0; i < n; ++i)
            verletze(r.uni() * kZeilen, r.uni() * kSpalten, menge * (.3f + .6f * r.uni()), 1.f + 6.f * r.uni(), .6f + 3.f * r.uni() * r.uni());
        for (int i = 0; i < 1 + int(menge * 5); ++i) {   // Risse
            float s = r.uni() * kSpalten; const float t = menge * (.5f + .5f * r.uni());
            for (int z = 0; z < kZeilen; ++z) { s = klemm(s + r.bi() * .9f, 1.f, kSpalten - 2.f); verletze(float(z), s, t * .55f, .6f, .55f); }
        }
    }
};

// Ein Koerper als Liste gedaempfter Eigenschwingungen
struct ObjektModell {
    int n = 0;
    float f[kObjModen]{}, sigma[kObjModen]{}, amp[kObjModen]{}; // Hz, 1/s, linear
    float grund = 220;                       // Frequenz, die auf die gespielte Note faellt
    float da = 1, db = 1e-6f;                // angepasstes Daempfungsgesetz sigma = da + db f^2
    int restLen = 0; float restRate = 48000;
    float rest[kRestLen]{};                  // Anschlaggeraeusch, das keine Mode erklaert

    void sortiere() {
        for (int i = 1; i < n; ++i) for (int j = i; j > 0 && f[j] < f[j - 1]; --j) {
            std::swap(f[j], f[j - 1]); std::swap(sigma[j], sigma[j - 1]); std::swap(amp[j], amp[j - 1]);
        }
    }
    void fertig() {
        sortiere();
        float m = 1e-9f; for (int i = 0; i < n; ++i) m = std::max(m, std::abs(amp[i]));
        for (int i = 0; i < n; ++i) amp[i] /= m;
        for (int i = 0; i < restLen; ++i) rest[i] /= m;
        // Grundton: tiefste Mode mit nennenswerter Energie
        float e = 0; for (int i = 0; i < n; ++i) e = std::max(e, amp[i] * amp[i] / std::max(.5f, sigma[i]));
        for (int i = 0; i < n; ++i) if (amp[i] * amp[i] / std::max(.5f, sigma[i]) > .05f * e) { grund = f[i]; break; }
        // Daempfungsgesetz (kleinste Quadrate in relativer Gewichtung), nicht negativ
        double s0 = 0, s1 = 0, s2 = 0, t0 = 0, t1 = 0;
        for (int i = 0; i < n; ++i) {
            const double w = double(amp[i] * amp[i]) / (sigma[i] * sigma[i] + 1e-6), x = double(f[i]) * f[i];
            s0 += w; s1 += w * x; s2 += w * x * x; t0 += w * sigma[i]; t1 += w * x * sigma[i];
        }
        const double det = s0 * s2 - s1 * s1;
        double A = det > 1e-12 * s0 * s2 ? (t0 * s2 - t1 * s1) / det : 0, B = det > 1e-12 * s0 * s2 ? (s0 * t1 - s1 * t0) / det : 0;
        if (B <= 0 || A <= 0) { A = s0 > 0 ? t0 / s0 * .7 : 1; B = s1 > 0 ? t0 / s1 * .3 : 1e-7; }
        da = float(std::max(.05, A)); db = float(std::max(1e-10, B));
    }
};

// Werksobjekte aus bekannten Formeln (Stab, Ring, Platte)
inline void werksobjekt(ObjektModell& o, int art) {
    o = ObjektModell(); Zufall r; r.s = 77u + uint32_t(art) * 991u;
    auto dazu = [&](float f, float s, float a) { if (o.n < kObjModen && f < 16000.f) { o.f[o.n] = f; o.sigma[o.n] = s; o.amp[o.n++] = a; } };
    auto klick = [&](float ms, float a) {
        o.restRate = 48000; o.restLen = int(ms * 48); float y = 0;
        for (int i = 0; i < o.restLen; ++i) { y += .5f * (r.bi() - y); o.rest[i] = a * y * std::exp(-5.f * float(i) / float(o.restLen)); }
    };
    switch (art) {
    case 0: // Klangschale: Ringmoden n(n^2-1)/sqrt(n^2+1), leicht unrund -> Schwebung
        for (int n = 2; n < 14; ++n) {
            const float q = float(n), v = q * (q * q - 1) / std::sqrt(q * q + 1) / 2.6833f, f = 210.f * v;
            const float s = .22f + 5.e-8f * f * f, a = 1.f / std::pow(q - 1, .75f);
            dazu(f, s, a); dazu(f * (1.0028f + .002f * r.uni()), s * 1.1f, a * .7f);
        }
        klick(9, .25f); break;
    case 1: // Stahlstab, beidseitig frei
        for (int n = 1; n < 22; ++n) {
            const float b = n == 1 ? 3.0112f : float(2 * n + 1), f = 392.f * b * b / (3.0112f * 3.0112f);
            dazu(f, .7f + 2.2e-7f * f * f, 1.f / std::pow(float(n), .55f));
        }
        klick(5, .5f); break;
    case 2: // Holzblock: dicker Stab, Schubweichheit staucht die Obertoene
        for (int n = 1; n < 16; ++n) {
            const float b = n == 1 ? 3.0112f : float(2 * n + 1), v = std::pow(b / 3.0112f, 1.62f), f = 520.f * v;
            dazu(f, 16.f + .021f * f, 1.f / std::pow(float(n), .8f));
        }
        klick(14, .7f); break;
    case 3: // Gong: duenne Platte, Chladni-Gesetz (m+2n)^p
        for (int m = 0; m < 12; ++m) for (int n = 0; n < 6; ++n) {
            if (m + n == 0) continue;
            const float v = std::pow(float(m + 2 * n), 1.55f), f = 92.f * v * (1.f + .035f * r.bi());
            dazu(f, .35f + 1.5e-3f * f * .5f, (.35f + .65f * r.uni()) / std::pow(v, .35f));
        }
        klick(25, .35f); break;
    default: // Weinglas: Biegemoden ~ n^2
        for (int n = 2; n < 11; ++n) {
            const float q = float(n), g = 560.f * std::sqrt((q * q * q * q / 16.f + .42f) / 1.42f);
            dazu(g, 1.1f + 1.6e-7f * g * g, 1.f / std::pow(q - 1, .6f)); dazu(g * 1.0019f, 1.3f + 1.6e-7f * g * g, .4f / std::pow(q - 1, .6f));
        }
        klick(4, .4f); break;
    }
    o.fertig();
}

} // namespace scope
