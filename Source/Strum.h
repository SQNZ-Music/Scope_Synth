// Scope Synth - Gitarrengriffe und Schlagmuster
#pragma once
#include <algorithm>
#include <cmath>

namespace scope {
constexpr int kSaiten = 6;
constexpr int stimmung[kSaiten] = {40, 45, 50, 55, 59, 64};   // E A D G H E

// Sucht zu den gegriffenen Tasten einen Griff, den eine Hand schafft. bund[i] = -1: Saite bleibt stumm.
// Der tiefste gespielte Ton bleibt der Basston. Weniger als drei verschiedene Toene: kein Griff.
inline bool gitarrenGriff(const int* noten, int n, int* bund) {
    int maske = 0, tief = 127; for (int i = 0; i < n; ++i) { maske |= 1 << (noten[i] % 12); tief = std::min(tief, noten[i]); }
    int arten = 0; for (int i = 0; i < 12; ++i) arten += (maske >> i) & 1;
    if (arten < 3) return false;
    const int bass = tief % 12; while (tief < 40) tief += 12;
    float best = -1e9f; int g[kSaiten], kand[kSaiten][8], zahl[kSaiten];
    for (int lage = 0; lage <= 11; ++lage) {
        for (int s = 0; s < kSaiten; ++s) { zahl[s] = 0; auto pruef = [&](int b) { if ((maske >> ((stimmung[s] + b) % 12)) & 1) kand[s][zahl[s]++] = b; }; if (lage <= 4) pruef(0); for (int b = std::max(1, lage); b <= std::max(1, lage) + 3; ++b) pruef(b); }
        for (int bs = 0; bs < 4; ++bs) {
            int wahl[kSaiten]{};
            for (;;) {
                bool gut = true; int deckt = 0, klingt = 0, finger = 0, min = 99, max = 0, amMin = 0, leer = 0;
                for (int s = 0; s < kSaiten; ++s) { g[s] = s < bs || zahl[s] == 0 ? -1 : kand[s][wahl[s]]; if (g[s] < 0) continue; ++klingt; deckt |= 1 << ((stimmung[s] + g[s]) % 12); if (g[s] == 0) ++leer; else { ++finger; if (g[s] < min) { min = g[s]; amMin = 0; } if (g[s] == min) ++amMin; max = std::max(max, g[s]); } }
                if (g[bs] < 0 || (stimmung[bs] + g[bs]) % 12 != bass) gut = false;
                if (finger > 4) { if (leer || amMin < 2 || finger - amMin > 3) gut = false; }   // Barre: ein Finger fuer den tiefsten Bund
                if (gut) {
                    int d = 0; for (int i = 0; i < 12; ++i) d += (deckt >> i) & 1; float p = 100.f * float(d) + 8.f * float(klingt) + .5f * float(leer) - 2.f * float(lage) - 1.2f * float(std::abs(stimmung[bs] + g[bs] - tief)) - 1.f * float(max - (min == 99 ? 0 : min)) - (finger > 4 ? 6.f : 0.f);
                    for (int s = bs + 1; s < kSaiten; ++s) { if (g[s] < 0) p -= 14; else if (g[s - 1] >= 0 && stimmung[s] + g[s] <= stimmung[s - 1] + g[s - 1]) p -= 9; }
                    if (p > best) { best = p; for (int s = 0; s < kSaiten; ++s) bund[s] = g[s]; }
                }
                int s = bs; for (; s < kSaiten; ++s) { if (zahl[s] > 0 && ++wahl[s] < zahl[s]) break; wahl[s] = 0; } if (s == kSaiten) break;
            }
        }
    }
    return best > -1e8f;
}

// Muster ueber einen Takt in Sechzehnteln: D/d Abschlag laut/leise, U/u Aufschlag, s kurzer Abschlag, x gedaempft,
// b Basssaite, 1..3 die hohen Saiten
constexpr int kStrumEinzeln = 3, kStrumArten = 13;
inline const char* strumMuster(int art) {
    static const char* const m[] = {"D---D---D---D---", "D-u-D-u-D-u-D-u-", "D---D-U---U-D-U-", "b---D-u-b---D-u-", "D-------D---D-u-", "----s-------s---", "D-xu-uxUD-xu-uxU", "b-3-2-1-b-3-2-1-", "b3212123b3212123"};
    return art > kStrumEinzeln && art < kStrumArten ? m[art - kStrumEinzeln - 1] : nullptr;
}
} // namespace scope
