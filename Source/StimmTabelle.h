// Erzeugt von Tools/stimm_tabelle.py, nicht von Hand aendern
#pragma once
namespace mundtab {
constexpr int nV=5, nK=7, nR=32;
constexpr float laenge=0.175f, schall=350.0f;
// ln A(x) = Summe a_k cos(k pi x), Reihenfolge U O A E I
constexpr float koeff[nV][nK]={
{0.50367f,-0.01315f,0.96416f,0.00889f,0.36762f,0.02035f,0.20560f},
{-0.03873f,-0.01403f,1.03205f,0.00269f,0.37210f,0.01903f,0.22119f},
{-0.88608f,0.00119f,0.51042f,-0.00379f,0.11576f,0.00153f,0.09729f},
{0.49961f,-0.00010f,-0.62140f,-0.00051f,0.09454f,0.00416f,0.11323f},
{0.93779f,-0.00060f,-0.79460f,-0.00221f,0.12251f,0.00809f,0.17481f},
};
}
