#!/usr/bin/env python3
"""Berechnet Rohrformen des Vokaltrakts fuer U O A E I.

Ziel sind die Mediane maennlicher Sprecher aus dem Kiel Corpus (Paetzold und Simpson 1997, Tabelle 2b),
F1 und F2 um 25 % (logarithmisch) vom neutralen Rohr weggerueckt, damit gesungene Vokale deutlich bleiben.
Rohr: 17,5 cm, Stimmlippen geschlossen, Lippen offen, ln A(x) = Summe a_k cos(k pi x) (Schroeder, Mermelstein).
Resonanzen aus einer Kette von 32 Kammern (Webster-Gleichung). Schreibt Source/StimmTabelle.h
"""
import numpy as np
from scipy.optimize import least_squares
from scipy.linalg import eigh_tridiagonal
N, KO, C, LAENGE = 32, 7, 350.0, .175
x = (np.arange(N)+.5)/N; COS = np.array([np.cos((k+1)*np.pi*x) for k in range(KO)])
def formanten(a, n=8):
    A = np.exp(a@COS); dx = LAENGE/N; G = np.r_[(A[:-1]+A[1:])/2/dx, 2*A[-1]/dx]; V = A*dx
    d = np.r_[G[0], G[:-1]+G[1:]]/V; e = -G[:-1]/np.sqrt(V[:-1]*V[1:])
    return np.sqrt(eigh_tridiagonal(d, e, select='i', select_range=(0, n-1))[0])*C/(2*np.pi)
MESS = {'U': (309, 961, 2366), 'O': (380, 907, 2415), 'A': (639, 1225, 2477), 'E': (372, 1879, 2486), 'I': (290, 1986, 2493)}
neutral = formanten(np.zeros(KO)); assert np.allclose(neutral[:4], [500, 1500, 2500, 3500], rtol=.01), neutral
zeilen = []
for v, (f1, f2, f3) in MESS.items():
    ziel = np.array([500*(f1/500)**1.25, 1500*(f2/1500)**1.25, f3, 3400])
    r = least_squares(lambda a: np.r_[np.log(formanten(a)[:4]/ziel)*60, a*.12*np.arange(1, KO+1)**.5], np.zeros(KO))
    f = formanten(r.x); A = np.exp(r.x@COS); print(v, np.round(f[:5]).astype(int), 'Ziel', np.round(ziel).astype(int), 'Flaeche %.2f..%.2f' % (A.min(), A.max()))
    assert np.all(abs(f[:4]/ziel-1) < .03); zeilen.append(r.x)
with open('Source/StimmTabelle.h', 'w') as o:
    o.write('// Erzeugt von Tools/stimm_tabelle.py, nicht von Hand aendern\n#pragma once\nnamespace mundtab {\n')
    o.write(f'constexpr int nV={len(zeilen)}, nK={KO}, nR={N};\nconstexpr float laenge={LAENGE}f, schall={C}f;\n// ln A(x) = Summe a_k cos(k pi x), Reihenfolge U O A E I\nconstexpr float koeff[nV][nK]={{\n')
    for z in zeilen: o.write('{'+','.join(f'{q:.5f}f' for q in z)+'},\n')
    o.write('};\n}\n')
