// Scope Synth - alle Regler an einer Stelle: Kennung, Name, Vorgabe, Anzeige, Erklaerung
#pragma once
#include "Klang.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace scope {
inline juce::String U(const char* s) { return juce::String::fromUTF8(s); }

struct Regler { const char* id; const char* name; float vorgabe; bool bipolar; const char* hilfe; };

inline const Regler engineRegler[kEngines][6] = {
    {{"zeit1", "Tiefe", .6f, false, "Wie stark das Medium im Takt pulsiert. Unterhalb einer Schwelle klingt es nur aus, darüber wächst der Ton von selbst."},
     {"zeit2", "Puls", .3f, false, "Form des Zeittakts. Weich ergibt fast einen Sinus, schmal öffnet höhere Impulslücken und damit Obertöne."},
     {"zeit3", "Dichte", 0.f, false, "Mehr Wellen im Medium. Was nicht zum Takt passt, verklingt, der Rest kristallisiert."},
     {"zeit4", "Wettbewerb", .2f, false, "Teilen sich die Teiltöne die Energie, oder gewinnt am Ende einer?"},
     {"zeit5", "Risse", 0.f, false, "Wie oft das Medium schlagartig umspringt. Laufende Wellen wechseln dabei sofort die Frequenz."},
     {"zeit6", "Sprung", 0.f, true, "Wie weit ein Zeitriss die Wellen verschiebt. Wirkt nur, wenn Risse aufgedreht ist."}},
    {{"mem1", "Fließgrenze", .6f, false, "Ab welcher Kraft sich das Material bleibend verformt. Niedrig: weich und schnell müde."},
     {"mem2", "Ermüdung", .25f, false, "Wie schnell dein Spiel das Material beschädigt."},
     {"mem3", "Heilung", 0.f, false, "Wie schnell Schäden ausheilen. Null heißt: Narben bleiben."},
     {"mem4", "Rasseln", .3f, false, "Beschädigte Stellen öffnen und schließen sich beim Schwingen und schnarren."},
     {"mem5", "Verzug", 0.f, false, "Wie stark Schäden die Stimmung verziehen. Null hält den Grundton."},
     {"mem6", "Spur", .3f, false, "Wie weit sich Verschleiß auf Nachbartöne und Nachbarstellen ausbreitet."}},
    {{"obj1", "Größe", 0.f, true, "Macht den Körper größer oder kleiner, ohne die Tonhöhe zu ändern. Dämpfung und Klangfarbe folgen der Physik."},
     {"obj2", "Material", 0.f, true, "Links Holz, Mitte das Original, rechts Glas."},
     {"obj3", "Biegung", 0.f, true, "Staucht oder spreizt die Teiltöne, als würde der Körper verformt."},
     {"obj4", "Kreuzung", 0.f, false, "Verschmilzt Körper A Schwingung für Schwingung mit Körper B."},
     {"obj5", "Spannung", 0.f, false, "Harte Anschläge spannen den Körper, die Tonhöhe steigt und fällt zurück."},
     {"obj6", "Anschlagrest", .5f, false, "Das Geräusch des Anschlags, das keine Schwingung erklärt."}},
    {{"geo1", "Dimension", .1667f, false, "1D ist eine Saite, 2D eine Trommel, 3D eine Kugel. Danach wird es unvorstellbar, aber berechenbar."},
     {"geo2", "Krümmung", 0.f, true, "Links hyperbolischer Raum, Mitte flach, rechts kugelförmig."},
     {"geo3", "Rotation", 0.f, false, "Dreht den Raum. Umlaufende Schwingungen spalten sich und schweben im Stereobild."},
     {"geo4", "Harmonie", 0.f, false, "Zieht die Teiltöne des Raums auf die Naturtonreihe."},
     {"geo5", "Spannung", 0.f, false, "Harte Anschläge spannen den Raum, die Tonhöhe gleitet."},
     {"geo6", "Raumwelle", 0.f, false, "Eine Welle läuft durch die Krümmung und verbiegt alle Teiltöne."}},
    {{"stim1", "Vokal", .5f, false, "Formt den Mund stufenlos von U über O, A und E bis I."},
     {"stim2", "Wesen", 0.f, true, "Links singt ein Insekt, in der Mitte ein Mensch, rechts ein Riese. Die Tonhöhe bleibt gleich."},
     {"stim3", "Pressung", .4f, false, "Links weich und samtig, rechts gepresst und scharf."},
     {"stim4", "Hauch", .25f, false, "Luft in der Stimme. Ganz rechts wird sie zum Flüstern."},
     {"stim5", "Chor", 0.f, false, "Aus einer Stimme werden fünf, jede leicht verschieden."},
     {"stim6", "Körper", 0.f, false, "Ersetzt die Stimmlippen durch Körper A. So spricht ein Gong oder eine Klangschale."}},
    {{"ks1", "Material", .5f, false, "Links Darm und Nylon, Mitte Stahl, rechts gläsern mit gespreizten Obertönen."},
     {"ks2", "Leben", .35f, false, "Null ist eine klassische gezupfte Saite. Weiter rechts wächst ihre Welle weiter und klingt nicht mehr aus."},
     {"ks3", "Trommel", 0.f, false, "Kippt zufällig einzelne Werte um. Aus der Saite wird Schritt für Schritt eine Trommel."},
     {"ks4", "Zweitsaite", 0.f, false, "Eine zweite Saite schwingt mit und tauscht Energie mit der ersten."},
     {"ks5", "Intervall", 0.f, true, "Abstand der zweiten Saite in Halbtönen."},
     {"ks6", "Flirren", 0.f, false, "Lässt die Saitenlängen gegeneinander schwanken."}},
    {{"git1", "Saitenalter", .15f, false, "Links frisch aufgezogen und brillant, rechts alt und stumpf."},
     {"git2", "Abdämpfen", 0.f, false, "Der Handballen liegt auf den Saiten: Palm Mute."},
     {"git3", "Korpus", 0.f, true, "Links kleiner, rechts größer. Verschiebt die Resonanzen von Holz und Luft, bei E-Gitarren die der Box."},
     {"git4", "Mitschwingen", .3f, false, "Freie Saiten klingen leise mit, wenn ein passender Ton gespielt wird."},
     {"git5", "Verstärker", 0.f, false, "E-Gitarren laufen immer über den Verstärker, von sauber bis High Gain. Akustische werden beim Aufdrehen abgenommen."},
     {"git6", "Spielgeräusch", .3f, false, "Plektrum, Finger und das Quietschen beim Rutschen über umsponnene Saiten."}}};

inline const Regler allgemein[] = {
    {"m_charakter", "Charakter", 0.f, true, "Links klingt es vertraut und stimmig wie ein bekanntes Instrument, rechts fremd und wild. Mitte: wie gespeichert."},
    {"m_farbe", "Farbe", 0.f, true, "Links dunkel und weich, rechts hell und hart."},
    {"m_laenge", "Länge", 0.f, true, "Links kurz gezupft, rechts lang ausklingend."},
    {"m_bewegung", "Bewegung", 0.f, false, "Lässt den Klang langsam wandern und leicht vibrieren."},
    {"m_raum", "Raum", 0.f, true, "Links trocken, rechts riesiger Hall mit Echo."},
    {"trim", "Presetpegel", 0.f, true, "Gleicht die Lautstärke der Presets an."},
    {"schlag", "Anschlag", .8f, false, "Stärke des Schlags zu Beginn jeder Note."},
    {"haerte", "Härte", .5f, false, "Weicher Filz bis harter Stahl. Färbt auch das Rauschen."},
    {"rauschen", "Rauschen", 0.f, false, "Treibt den Körper an, solange die Taste gehalten wird."},
    {"strich", "Strich", 0.f, false, "Streicht den Körper wie mit einem Bogen."},
    {"extern", "Audio", 0.f, false, "Deine Spur über den Sidechain regt den Körper an, solange er klingt."},
    {"ort", "Ort", .2f, false, "Wo der Körper getroffen wird. Der Ort bestimmt, welche Teiltöne schwingen."},
    {"abkling", "Abklingen", .5f, false, "Wie lange der Körper nachschwingt."},
    {"hell", "Helligkeit", .6f, false, "Wie schnell hohe Schwingungen Energie verlieren."},
    {"env_a", "Attack", 0.f, false, "Einschwingzeit der Lautstärke."},
    {"env_d", "Decay", .5f, false, "Zeit bis zum Haltepegel."},
    {"env_s", "Sustain", 1.f, false, "Haltepegel, solange die Taste unten ist."},
    {"env_r", "Release", .42f, false, "Ausklang nach dem Loslassen."},
    {"cut", "Cutoff", 1.f, false, "Tiefpass am Ausgang jeder Stimme. Ganz rechts ist er aus."},
    {"reso", "Resonanz", 0.f, false, "Betont die Grenzfrequenz."},
    {"filthuelle", "Filterhülle", 0.f, true, "Wie stark die Hüllkurve den Cutoff bewegt."},
    {"gleiten", "Gleiten", 0.f, false, "Zeit, um zur neuen Note zu gleiten. Mit einer Stimme entsteht echtes Legato."},
    {"lfo1_tempo", "Tempo", .45f, false, "Geschwindigkeit, solange der LFO frei läuft."}, {"lfo1_tiefe", "Tiefe", 0.f, true, "Wie stark der LFO sein erstes Ziel bewegt. Links herum läuft er umgekehrt."}, {"lfo1_tiefe2", "Tiefe 2", 0.f, true, "Wie stark der LFO sein zweites Ziel bewegt."},
    {"lfo2_tempo", "Tempo", .2f, false, "Geschwindigkeit, solange der LFO frei läuft."}, {"lfo2_tiefe", "Tiefe", 0.f, true, "Wie stark der LFO sein erstes Ziel bewegt. Links herum läuft er umgekehrt."}, {"lfo2_tiefe2", "Tiefe 2", 0.f, true, "Wie stark der LFO sein zweites Ziel bewegt."},
    {"lfo3_tempo", "Tempo", .35f, false, "Geschwindigkeit, solange der LFO frei läuft."}, {"lfo3_tiefe", "Tiefe", 0.f, true, "Wie stark der LFO sein erstes Ziel bewegt. Links herum läuft er umgekehrt."}, {"lfo3_tiefe2", "Tiefe 2", 0.f, true, "Wie stark der LFO sein zweites Ziel bewegt."},
    {"lfo4_tempo", "Tempo", .55f, false, "Geschwindigkeit, solange der LFO frei läuft."}, {"lfo4_tiefe", "Tiefe", 0.f, true, "Wie stark der LFO sein erstes Ziel bewegt. Links herum läuft er umgekehrt."}, {"lfo4_tiefe2", "Tiefe 2", 0.f, true, "Wie stark der LFO sein zweites Ziel bewegt."},
    {"lfo5_tempo", "Tempo", .3f, false, "Geschwindigkeit, solange der LFO frei läuft."}, {"lfo5_tiefe", "Tiefe", 0.f, true, "Wie stark der LFO sein erstes Ziel bewegt. Links herum läuft er umgekehrt."}, {"lfo5_tiefe2", "Tiefe 2", 0.f, true, "Wie stark der LFO sein zweites Ziel bewegt."},
    {"lfo6_tempo", "Tempo", .65f, false, "Geschwindigkeit, solange der LFO frei läuft."}, {"lfo6_tiefe", "Tiefe", 0.f, true, "Wie stark der LFO sein erstes Ziel bewegt. Links herum läuft er umgekehrt."}, {"lfo6_tiefe2", "Tiefe 2", 0.f, true, "Wie stark der LFO sein zweites Ziel bewegt."},
    {"rad_tiefe", "Tiefe", 0.f, true, "Wie stark Modulationsrad und Aftertouch das Ziel bewegen."},
    {"strum_zeit", "Schlagdauer", .4f, false, "Wie lange das Plektrum über alle Saiten braucht. Links knackig, rechts gemütlich."},
    {"drive", "Drive", 0.f, false, "Sättigung vor Echo und Hall."},
    {"delay", "Echo", 0.f, false, "Pegel des Pingpong-Echos."}, {"delay_fb", "Feedback", .4f, false, "Wie oft sich das Echo wiederholt."},
    {"hall", "Hall", .18f, false, "Anteil des Raums."}, {"hall_groesse", "Hallzeit", .6f, false, "Länge des Hallausklangs."},
    {"laut", "Lautstärke", .7f, false, "Gesamtpegel. Ein weicher Begrenzer schützt vor Übersteuerung."}};

inline const Regler* finde(const juce::String& id) {
    for (auto& e : engineRegler) for (auto& r : e) if (id == r.id) return &r;
    for (auto& r : allgemein) if (id == r.id) return &r;
    return nullptr;
}
inline const char* wahlHilfe(const juce::String& id) {
    if (id == "obja") return "Der Körper, den du spielst. Eigenes ist dein analysiertes Sample.";
    if (id == "objb") return "Der zweite Körper für die Kreuzung.";
    if (id == "gitarre") return "Welche Gitarre: Saiten, Korpus, Tonabnehmer und Box ändern sich mit.";
    if (id == "strum") return "Akkorde wie auf der Gitarre anschlagen: einmal je Griff oder als Muster im Songtakt, solange du hältst.";
    if (id == "strum_griff") return "Gitarre macht aus deinem Akkord einen echten Griff mit bis zu sechs Saiten. Powerchord braucht nur eine Taste. Sonst klingen genau deine Töne.";
    if (id == "stimmen") return "Wie viele Noten gleichzeitig klingen dürfen.";
    if (id == "bend") return "Bereich des Pitchbend-Rads in Halbtönen.";
    if (id == "delay_zeit") return "Echozeit im Songtempo.";
    if (id.contains("ziel")) return "Was bewegt wird. Tipp: Rechtsklick auf einen Regler verbindet ihn direkt mit einem LFO.";
    if (id.endsWith("sync")) return "Frei nach Tempo oder fest im Songtakt.";
    if (id.endsWith("form")) return "Verlauf der Bewegung.";
    return "";
}
inline juce::StringArray engineNamen() { return {"Zeitkristall", U("Gedächtnis"), "Objekt", "Geometrie", "Stimme", "Saite", "Gitarre"}; }
inline juce::StringArray objektNamen() { return {"Klangschale", "Stahlstab", "Holzblock", "Gong", "Weinglas", "Eigenes"}; }
// Kennung zu jedem Ziel ab 7; leer, wo kein eigener Regler dahintersteht
inline const char* const zielId[kZiele] = {"", "", "", "", "", "", "", "ort", "abkling", "cut", "", "", "rauschen", "strich", "schlag", "haerte", "extern", "hell", "env_a", "env_d", "env_s", "env_r", "reso", "filthuelle", "drive", "delay", "delay_fb", "hall", "hall_groesse", "gleiten", "m_charakter", "m_farbe", "m_laenge", "m_bewegung", "m_raum", "lfo1_tempo", "lfo2_tempo", "lfo3_tempo", "lfo4_tempo", "lfo5_tempo", "lfo6_tempo"};
// engine < 0: allgemeine Namen fuer den Host
inline juce::StringArray zielNamen(int engine = -1) {
    juce::StringArray a; for (int i = 0; i < kZiele; ++i) a.add(i == 0 ? juce::String("Aus") : i <= 6 ? (engine < 0 ? "Regler " + juce::String(i) : U(engineRegler[engine][i - 1].name)) : i == 10 ? U("Tonhöhe") : i == 11 ? U("Lautstärke") : i >= 35 ? "LFO " + juce::String(i - 34) + " Tempo" : U(finde(zielId[i])->name)); return a;
}
inline int zielNr(const juce::String& id, int engine) {
    for (int i = 0; i < 6; ++i) if (id == engineRegler[engine][i].id) return i + 1;
    if (id == "laut") return 11; for (int i = 7; i < kZiele; ++i) if (id == zielId[i]) return i; return 0;
}
inline juce::StringArray gitarrenNamen() { return {"Nylon", "Western", "Jazz", "Single Coil", "Humbucker"}; }
inline juce::StringArray strumNamen() { return {"Aus", "Abschlag", "Aufschlag", "Ab und auf", "Viertel", "Achtel", "Pop", "Folk", "Ballade", "Reggae", "Funk", "Zupfen", "Zupfen schnell"}; }
inline juce::StringArray syncNamen() { return {"Frei", "8 Takte", "4 Takte", "2 Takte", "1 Takt", "1/2", "1/4", "1/4 T", "1/8", "1/8 T", "1/16", "1/16 T", "1/32"}; }
inline juce::StringArray formNamen() { return {"Sinus", "Dreieck", U("Säge ab"), "Rechteck", "Zufall", "Weicher Zufall", U("Säge auf"), "Puls", "Zupfer", "Anschwellen", "Treppe", U("Hüpfball"), "Herzschlag", "Doppelwelle", "Gezeichnet"}; }
inline juce::StringArray delayNamen() { return {"1/32", "1/16", "1/8 T", "1/16 P", "1/8", "1/8 P", "1/4", "1/4 P", "1/2"}; }

inline juce::String zahl(float v, int n) { return juce::String(v, n).replaceCharacter('.', ','); }
inline juce::String prozent(float v) { return juce::String(juce::roundToInt(v * 100)) + " %"; }
inline juce::String zeitText(float s) { return s < 1 ? juce::String(juce::roundToInt(s * 1000)) + " ms" : zahl(s, s < 10 ? 1 : 0) + " s"; }
inline juce::String text(const juce::String& id, float v) {
    if (id == "trim") return (v > 0 ? "+" : "") + zahl(v * 30, 1) + " dB";
    if (id == "m_charakter" || id == "m_farbe" || id == "m_laenge" || id == "m_raum") { const char* w[4][2] = {{"vertraut", "fremd"}, {"dunkel", "hell"}, {"kurz", "lang"}, {"trocken", "weit"}}; const int k = id == "m_charakter" ? 0 : id == "m_farbe" ? 1 : id == "m_laenge" ? 2 : 3; return std::abs(v) < .005f ? juce::String("wie gespeichert") : juce::String(w[k][v > 0]) + " " + juce::String(juce::roundToInt(std::abs(v) * 100)); }
    if (id == "stim1") { const char* b[] = {"U", "O", "A", "E", "I"}; const float x = v * 4; const int i = juce::jmin(3, int(x)); const float t = x - float(i); return t < .15f ? juce::String(b[i]) : t > .85f ? juce::String(b[i + 1]) : juce::String(b[i]) + U("→") + b[i + 1]; }
    if (id == "stim2") return std::abs(v) < .005f ? juce::String("Mensch") : (v < 0 ? "Insekt " : "Riese ") + juce::String(juce::roundToInt(std::abs(v) * 100));
    if (id == "ks5") { const int h = juce::roundToInt(v * 12); return (h > 0 ? "+" : "") + juce::String(h) + " HT"; }
    if (id == "zeit3") return zahl(1 + 3 * v, 2) + U("×");
    if (id == "zeit5") { const float r = wert::risse(v); return r <= 0 ? juce::String("aus") : zahl(r, 1) + " Hz"; }
    if (id == "zeit6") return (v > 0 ? "+" : "") + zahl(v * 24, 1) + " HT";
    if (id == "obj1") return zahl(std::pow(2.f, 2 * v), 2) + U("×");
    if (id == "obj2") return std::abs(v) < .005f ? juce::String("Original") : (v < 0 ? "Holz " : "Glas ") + juce::String(juce::roundToInt(std::abs(v) * 100));
    if (id == "geo1") return zahl(wert::dimension(v), 2) + " D";
    if (id == "geo2") return std::abs(v) < .005f ? juce::String("flach") : (v < 0 ? "hyperb. " : U("sphär. ")) + juce::String(juce::roundToInt(std::abs(v) * 100));
    if (id == "geo3") return zahl(wert::rotation(v), 1) + " Hz";
    if (id == "strum_zeit") return zeitText(wert::strumZeit(v));
    if (id == "abkling") return zeitText(wert::t60(v));
    if (id == "env_a") return zeitText(wert::attack(v));
    if (id == "env_d" || id == "env_r") return zeitText(wert::decay(v));
    if (id == "cut") { const float f = wert::cutoff(v); return v >= .999f ? juce::String("offen") : f < 1000 ? juce::String(juce::roundToInt(f)) + " Hz" : zahl(f / 1000, 1) + " kHz"; }
    if (id == "gleiten") return v <= 0 ? juce::String("aus") : zeitText(wert::gleit(v));
    if (id.endsWith("tempo")) return zahl(wert::lfo(v), 2) + " Hz";
    return prozent(v);
}
} // namespace scope
