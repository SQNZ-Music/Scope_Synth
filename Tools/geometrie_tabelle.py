#!/usr/bin/env python3
"""Berechnet die Eigenfrequenzen einer Trommel in d Dimensionen mit Raumkruemmung K.

Geodaetischer Ball mit Radius 1, Rand eingespannt (Dirichlet). Radialgleichung:
  R'' + (d-1) ct_K(r) R' + (lam - l(l+d-2)/sn_K(r)^2) R = 0
Mit u = sn^((d-1)/2) R wird daraus  -u'' + [(nu^2-1/4)/sn^2 - K((d-1)/2)^2] u = lam u,
nu = l + d/2 - 1. Geloest mit Jacobi-Spektralkollokation fuer u = r^(nu+1/2) g(r).
Schreibt Source/GeometrieTabelle.h
"""
import numpy as np, sys
from scipy.special import jn_zeros
L, N = 8, 6
D = np.linspace(1.0, 7.0, 25)
K = np.concatenate([np.linspace(-12.5, 0, 11), np.linspace(0, 6.0, 7)[1:]])

def cheb(n):
    x = np.cos(np.pi*np.arange(n+1)/n); c = np.r_[2, np.ones(n-1), 2]*(-1)**np.arange(n+1)
    X = np.tile(x, (n+1, 1)).T; dX = X-X.T
    M = np.outer(c, 1/c)/(dX+np.eye(n+1)); return M-np.diag(M.sum(1)), x

M, x = cheb(64)          # gerade Funktion g(r): halbes Gitter r>0, (Trefethen, Spectral Methods)
def eig(l, d, k, n=N):
    """g(r) gerade: R = r^l g(r)"""
    D2 = M@M; h = len(x)//2       # x[0]=1 ... x[h-1]>0, x[h]=0 (65 Punkte, Mitte = 0)
    r = x[:h+1]
    s = np.sqrt(abs(k))
    rr = np.where(r == 0, 1, r)
    if k < -1e-9: sn, ct = np.sinh(s*rr)/s, s/np.tanh(s*rr)
    elif k > 1e-9: sn, ct = np.sin(s*rr)/s, s/np.tan(s*rr)
    else: sn, ct = rr, 1/rr
    def even(A):              # gerade Fortsetzung falten
        B = A[:h+1, :h+1].copy(); B[:, :h] += A[:h+1, :h:-1]; return B
    E1, E2 = even(M), even(D2)
    # R=r^l g: g'' + (2l/r+(d-1)ct) g' + [ l(l-1)/r^2 + (d-1)l ct/r - l(l+d-2)/sn^2 ] g = -lam g
    a = 2*l/rr+(d-1)*ct
    b = l*(l-1)/rr**2+(d-1)*l*ct/rr-l*(l+d-2)/sn**2
    A = E2+a[:, None]*E1+np.diag(b)
    # r=0: g'/r -> g'' ; b-Grenzwert: ct/r -> 1/r^2-K/3, 1/sn^2 -> 1/r^2+K/3
    A[h] = (1+2*l+d-1)*E2[h]; A[h, h] += -(d-1)*l*k/3-l*(l+d-2)*k/3
    lam = np.linalg.eigvals(-A[1:, 1:])
    lam = np.sort(lam[(abs(lam.imag) < 1e-6*abs(lam.real)+1e-9) & (lam.real > 0)].real)
    return lam[:n]

if __name__ == '__main__':
    # Pruefung 1: flach, d=2 -> Bessel-Nullstellen; d=1 -> cos/sin; d=3 -> n*pi
    for l in range(L): assert np.allclose(np.sqrt(eig(l, 2, 0)), jn_zeros(l, N), rtol=1e-8), l
    assert np.allclose(np.sqrt(eig(0, 3, 0)), np.pi*np.arange(1, N+1), rtol=1e-8)
    assert np.allclose(np.sqrt(eig(0, 1, 0)), np.pi*(np.arange(N)+.5), rtol=1e-8)
    # d=3 gekruemmt ist exakt loesbar: lam = (n pi)^2 - K
    for k in (-12, -3, 2, 6): assert np.allclose(eig(0, 3, k), (np.pi*np.arange(1, N+1))**2-k, rtol=1e-7), k
    # Pruefung 2: hyperbolische Trommel, r0=0.94, K=-4 (Lenggenhager u.a. 2022): Mode n=1,l=0 ist die 6., flach die 4.
    def rang(k):
        w = sorted((v, l, n) for l in range(12) for n, v in enumerate(eig(l, 2, k)))
        return [(l, n) for _, l, n in w].index((0, 1))+1
    kh = -4*np.arctanh(.94)**2
    print('Rang flach', rang(0), ' hyperbolisch', rang(kh), ' K normiert %.2f' % kh)
    assert rang(0) == 4 and rang(kh) == 6
    T = np.zeros((len(D), len(K), L, N))
    for i, d in enumerate(D):
        for j, k in enumerate(K):
            for l in range(L):
                e = eig(l, d, k); assert len(e) == N and np.all(e > 0), (d, k, l, e)
                T[i, j, l] = np.sqrt(e)
    print('Bereich', T.min(), T.max())
    with open('Source/GeometrieTabelle.h', 'w') as f:
        f.write('// Erzeugt von Tools/geometrie_tabelle.py, nicht von Hand aendern\n#pragma once\nnamespace geo {\n')
        f.write(f'constexpr int nD={len(D)}, nK={len(K)}, nL={L}, nN={N};\nconstexpr float dMin={D[0]}f, dMax={D[-1]}f;\n')
        f.write('constexpr float kGitter[nK]={'+','.join(f'{v:.6g}f' if '.' in f'{v:.6g}' else f'{v:.6g}.f' for v in K)+'};\n')
        f.write('// Wellenzahl sqrt(lambda) [d][K][l][n]\nconstexpr float tab[nD*nK*nL*nN]={\n')
        v = T.ravel()
        for i in range(0, len(v), 12): f.write(','.join(f'{q:.5f}f' for q in v[i:i+12])+',\n')
        f.write('};\n}\n')
