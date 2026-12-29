// Scope Synth - rechnet eine Aufnahme in einen schwingenden Koerper um.
// Verfahren: Analyse durch Synthese. In jeder Runde wird die staerkste Spektrallinie gesucht,
// auf Null heruntergemischt, Frequenz und Abklingen aus Phase und Pegel der Huellkurve bestimmt,
// die gedaempfte Schwingung per kleinster Quadrate eingepasst und vom Signal abgezogen.
#pragma once
#include "Modell.h"
#include <complex>

namespace scope {

inline void fft(std::vector<std::complex<float>>& x) {
    const size_t n = x.size();
    for (size_t i = 1, j = 0; i < n; ++i) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(x[i], x[j]); }
    for (size_t len = 2; len <= n; len <<= 1) {
        const size_t h = len / 2; std::vector<std::complex<float>> w(h);
        for (size_t k = 0; k < h; ++k) w[k] = std::polar(1.f, -2.f * kPi * float(k) / float(len));
        for (size_t i = 0; i < n; i += len) for (size_t k = 0; k < h; ++k) {
            const auto a = x[i + k], b = x[i + k + h], c = std::complex<float>(b.real() * w[k].real() - b.imag() * w[k].imag(), b.real() * w[k].imag() + b.imag() * w[k].real());
            x[i + k] = a + c; x[i + k + h] = a - c;
        }
    }
}

// fortschritt: optional 0..1. Gibt false zurueck, wenn nichts Brauchbares gefunden wurde.
inline bool analysiere(const float* ein, int len, float fs, ObjektModell& o, std::atomic<float>* fortschritt = nullptr) {
    using C = std::complex<double>;
    o = ObjektModell();
    float spitze = 0; for (int i = 0; i < len; ++i) if (std::isfinite(ein[i])) spitze = std::max(spitze, std::abs(ein[i]));
    if (spitze < 1e-5f || len < 512) return false;
    int an = 0; while (an < len && std::abs(ein[an]) < .08f * spitze) ++an;
    an = std::max(0, an - int(.001f * fs));
    // Spitze in den ersten 60 ms: danach schwingt der Koerper frei
    int p = an; for (int i = an; i < std::min(len, an + int(.06f * fs)); ++i) if (std::abs(ein[i]) > std::abs(ein[p])) p = i;
    const int start = std::min(p, len - 256), N = std::min(len - start, int(2.7f * fs));
    std::vector<float> r(static_cast<size_t>(N)); for (int i = 0; i < N; ++i) { const float v = ein[start + i] / spitze; r[size_t(i)] = std::isfinite(v) ? v : 0.f; }
    const std::vector<float> orig = r;
    size_t F = 2048; while (F < size_t(N) && F < 32768) F <<= 1;
    std::vector<std::complex<float>> X(F);
    double e0 = 0; for (float v : r) e0 += double(v) * v;
    struct M { double f, s; C c; }; std::vector<M> moden;
    std::vector<float> sperre(F / 2, 1.f);

    for (int runde = 0; runde < 90 && int(moden.size()) < kObjModen; ++runde) {
        if (fortschritt) fortschritt->store(float(std::max<int>(runde / 2, int(moden.size()))) / float(kObjModen));
        for (size_t i = 0; i < F; ++i) { const float w = i < size_t(N) ? .5f + .5f * std::cos(kPi * float(i) / float(std::min<size_t>(F, size_t(N)))) : 0.f; X[i] = i < size_t(N) ? r[i] * w : 0.f; }
        fft(X);
        size_t k = 0; float best = 0;
        for (size_t i = size_t(28.f / fs * float(F)) + 1; i < size_t(.46f * float(F)); ++i) { const float m = std::norm(X[i]) * sperre[i]; if (m > best) { best = m; k = i; } }
        if (!k) break;
        const double fk = double(k) * fs / double(F);
        M gut{0, 0, {}}; double gewinn = 0;
        for (int B : {192, 768, 3072}) {           // kurze bis lange Mittelung
            if (B * 3 > N) continue;
            const int H = B / 2; const C dreh = std::polar(1.0, -2 * kPi * fk / fs);
            std::vector<C> h; const int bl = std::min((N - B) / H + 1, 240);
            C osz(1, 0); std::vector<C> halb(size_t(bl) + 1);
            for (int j = 0; j <= bl; ++j) { C s(0, 0); for (int i = 0; i < H && j * H + i < N; ++i) { s += osz * double(r[size_t(j * H + i)]); osz *= dreh; } osz /= std::abs(osz); halb[size_t(j)] = s; }
            for (int j = 0; j < bl; ++j) h.push_back(halb[size_t(j)] + halb[size_t(j) + 1]);
            double mx = 0; size_t jm = 0; for (size_t j = 0; j < h.size(); ++j) if (std::abs(h[j]) > mx) { mx = std::abs(h[j]); jm = j; }
            double sw = 0, st = 0, stt = 0, sl = 0, slt = 0, sp = 0, spt = 0, phi = 0; int nn = 0;
            for (size_t j = jm; j < h.size(); ++j) {
                const double a = std::abs(h[j]); if (a < .06 * mx) break;
                if (j > jm) phi += std::arg(h[j] * std::conj(h[j - 1]));
                const double t = double(j) * H / fs, w = a * a;
                sw += w; st += w * t; stt += w * t * t; sl += w * std::log(a); slt += w * t * std::log(a); sp += w * phi; spt += w * t * phi; ++nn;
            }
            if (nn < 3) continue;
            const double det = sw * stt - st * st; if (det <= 0) continue;
            const double s = klemm(float(-(sw * slt - st * sl) / det), .1f, 900.f), df = (sw * spt - st * sp) / det / (2 * kPi);
            const double f = fk + klemm(float(df), -60.f, 60.f); if (f < 20 || f > .47 * fs) continue;
            const C sch = std::exp(C(-s / fs, 2 * kPi * f / fs)); C e(1, 0);
            // reelle Einpassung von cos- und sin-Anteil
            double cc = 0, ss = 0, cs = 0, xc = 0, xs = 0;
            const int T = std::min(N, int(9.0 / s * fs) + 64);
            for (int i = 0; i < T; ++i) { const double c = e.real(), q = e.imag(), x = r[size_t(i)]; cc += c * c; ss += q * q; cs += c * q; xc += x * c; xs += x * q; e *= sch; }
            const double d2 = cc * ss - cs * cs; if (d2 <= 1e-12) continue;
            const double A = (xc * ss - xs * cs) / d2, Bq = (xs * cc - xc * cs) / d2, g = A * xc + Bq * xs;
            if (g > gewinn) { gewinn = g; gut = {f, s, C(A, Bq)}; }
        }
        if (gewinn < 2e-6 * e0) { for (size_t i = k > 2 ? k - 2 : 0; i < std::min(F / 2, k + 3); ++i) sperre[i] = 0; if (best < 1e-7f * float(F)) break; continue; }
        const C sch = std::exp(C(-gut.s / fs, 2 * kPi * gut.f / fs)); C e(1, 0);
        for (int i = 0; i < N; ++i) { r[size_t(i)] -= float(gut.c.real() * e.real() + gut.c.imag() * e.imag()); e *= sch; if ((i & 1023) == 0 && std::norm(e) < 1e-12) break; }
        // sehr nahe Linie derselben Mode zusammenfassen
        bool drin = false;
        for (auto& m : moden) if (std::abs(m.f - gut.f) < .12 + .08 * gut.s && std::abs(std::log(m.s / gut.s)) < .4) { m.c += gut.c; drin = true; break; }
        if (!drin) moden.push_back(gut);
    }
    for (auto& m : moden) if (std::abs(m.c) > 1e-4) { o.f[o.n] = float(m.f); o.sigma[o.n] = float(m.s); o.amp[o.n++] = float(std::abs(m.c)); }
    if (o.n < 1) return false;
    // Rest: Anstieg im Original plus was die Moden nicht erklaeren, 300 ms lang ausgeblendet
    const int vor = start - an; o.restRate = fs; o.restLen = std::min(kRestLen, std::min(vor + N, int(.3f * fs)));
    for (int i = 0; i < o.restLen; ++i) { const float v = i < vor ? ein[an + i] / spitze : r[size_t(i - vor)]; const float u = float(i) / float(o.restLen); o.rest[i] = v * (1 - u) * (1 - u); }
    o.fertig();
    if (fortschritt) fortschritt->store(1.f);
    return true;
}

} // namespace scope
