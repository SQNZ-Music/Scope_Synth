// Scope Synth - Werksklaenge. Nicht genannte Regler stehen auf Vorgabe.
#pragma once
#include <cstdint>
namespace scope {
struct Preset { const char* name; int engine; const char* werte; uint32_t narbenKeim; float narben; };
inline const Preset presets[] = {
    // --- Zeitkristall
    {"Erster Kristall", 0, "zeit1=.62 zeit2=.34 zeit4=.15 abkling=.55 hell=.62 env_r=.5 hall=.28 delay=.12 lfo1_ziel=2 lfo1_tiefe=.16 lfo1_tempo=.25", 0, 0},
    {"Aus dem Rauschen", 0, "zeit1=.36 zeit2=.5 zeit3=.35 zeit4=.1 schlag=0 rauschen=.55 haerte=.7 env_a=.42 env_r=.62 abkling=.45 hall=.45 hall_groesse=.8", 0, 0},
    {"Zeitriss Bass", 0, "zeit1=.8 zeit2=.62 zeit4=.05 zeit5=.42 zeit6=.5 schlag=1 haerte=.7 hell=.75 abkling=.4 env_r=.25 drive=.35 cut=.72 filthuelle=.1 hall=.06 stimmen=1 gleiten=.18", 0, 0},
    {"Floquet Orgel", 0, "zeit1=.75 zeit2=.75 zeit3=.333 zeit4=0 hell=.5 env_a=.12 env_r=.32 hall=.3 lfo1_ziel=1 lfo1_tiefe=.12 lfo1_tempo=.75", 0, 0},
    {"Eislicht Fläche", 0, "zeit1=.66 zeit2=.62 zeit3=.68 zeit4=.3 schlag=.3 env_a=.5 env_r=.68 hell=.72 abkling=.62 hall=.55 hall_groesse=.86 lfo1_ziel=3 lfo1_tiefe=.14 lfo1_tempo=.12 lfo2_ziel=7 lfo2_tiefe=.4 lfo2_tempo=.2", 0, 0},
    {"Gebrochene Uhr", 0, "zeit1=.7 zeit2=.55 zeit3=.5 zeit4=.4 zeit5=.62 zeit6=-.29 schlag=.9 haerte=.8 abkling=.35 env_r=.35 delay=.35 delay_zeit=5 delay_fb=.55 hall=.25 lfo1_ziel=6 lfo1_form=4 lfo1_tiefe=.5 lfo1_tempo=.6", 0, 0},
    {"Kristall Zupfer", 0, "zeit1=.22 zeit2=.6 zeit4=0 schlag=1 haerte=.82 env_s=0 env_d=.4 env_r=.4 abkling=.45 hell=.8 delay=.25 delay_zeit=5 hall=.22", 0, 0},
    // --- Gedaechtnis
    {"Neue Saite", 1, "mem1=.85 mem2=.12 mem4=.3 schlag=.9 haerte=.72 ort=.16 abkling=.62 hell=.82 env_r=.4 hall=.2", 0, 0},
    {"Hundert Jahre", 1, "mem1=.6 mem2=.2 mem4=.72 mem5=.25 schlag=.95 haerte=.6 ort=.22 abkling=.58 hell=.74 env_r=.5 hall=.3", 1911, .55f},
    {"Selbstheilend", 1, "mem1=.28 mem2=.62 mem3=.55 mem4=.55 mem5=.45 mem6=.5 schlag=1 haerte=.55 abkling=.6 hell=.78 delay=.2 hall=.3", 0, 0},
    {"Rostiger Bogen", 1, "mem1=.7 mem2=.15 mem4=.6 schlag=0 strich=.62 ort=.12 abkling=.55 hell=.7 env_a=.3 env_r=.4 hall=.35 lfo1_ziel=10 lfo1_tiefe=.09 lfo1_tempo=.76", 77, .4f},
    {"Kurz vor dem Bruch", 1, "mem1=.16 mem2=.8 mem4=.9 mem5=.7 schlag=1 haerte=.85 ort=.35 abkling=.5 hell=.85 drive=.45 delay=.2 hall=.2", 4242, .85f},
    {"Verzogenes Kalimba", 1, "mem1=.8 mem4=.45 mem5=.35 schlag=.9 haerte=.5 ort=.45 abkling=.42 hell=.6 env_r=.55 hall=.25 delay=.15", 5, .5f},
    // --- Objekt
    {"Klangschale", 2, "obja=0 obj6=.4 schlag=.85 haerte=.45 abkling=.6 hell=.75 env_r=.72 hall=.3", 0, 0},
    {"Gläserner Gong", 2, "obja=3 objb=4 obj4=.45 obj2=.3 obj5=.25 schlag=.9 haerte=.5 abkling=.58 env_r=.7 hall=.4 hall_groesse=.75", 0, 0},
    {"Riesenmarimba", 2, "obja=2 obj1=.55 obj2=-.2 schlag=1 haerte=.4 abkling=.62 env_r=.6 hall=.25", 0, 0},
    {"Biegsamer Stahl", 2, "obja=1 obj3=-.45 obj5=.6 schlag=1 haerte=.6 abkling=.52 env_r=.55 delay=.2 hall=.3 lfo1_ziel=3 lfo1_tiefe=.12 lfo1_tempo=.4", 0, 0},
    {"Gestrichenes Glas", 2, "obja=4 obj6=0 schlag=0 strich=.6 ort=.3 abkling=.62 env_a=.42 env_r=.6 hall=.5 hall_groesse=.8", 0, 0},
    {"Körperwandler", 2, "obja=1 objb=2 obj4=.5 obj6=.6 schlag=.95 abkling=.55 lfo1_ziel=4 lfo1_tiefe=1 lfo1_form=5 lfo1_tempo=.35 delay=.25 hall=.25 env_r=.5", 0, 0},
    // --- Geometrie
    {"Hyperbolische Trommel", 3, "geo1=.1667 geo2=-.85 geo5=.35 schlag=1 haerte=.55 ort=.3 abkling=.46 env_r=.5 hall=.25", 0, 0},
    {"Vierte Dimension", 3, "geo1=.5 geo3=.3 geo4=.55 schlag=.85 haerte=.6 ort=.35 abkling=.62 hell=.7 env_r=.66 hall=.35", 0, 0},
    {"Raumzeitwelle", 3, "geo1=.3 geo2=-.2 geo3=.25 geo6=.45 schlag=.25 rauschen=.6 haerte=.55 env_a=.48 env_r=.68 abkling=.65 hall=.5 hall_groesse=.85", 0, 0},
    {"Saite wird Kugel", 3, "geo1=.15 geo4=.2 schlag=.9 haerte=.7 ort=.25 abkling=.6 hell=.78 env_r=.55 lfo1_ziel=1 lfo1_tiefe=.3 lfo1_tempo=.12 hall=.3 delay=.15", 0, 0},
    {"Kugelwelt Glocke", 3, "geo1=.34 geo2=.8 geo3=.4 geo4=.35 schlag=.9 haerte=.75 ort=.4 abkling=.68 hell=.8 env_r=.7 hall=.4", 0, 0},
    {"Sieben D", 3, "geo1=1 geo2=-.4 geo3=.5 geo5=.4 schlag=1 haerte=.7 ort=.6 abkling=.55 hell=.75 env_r=.5 delay=.3 delay_zeit=7 hall=.35", 0, 0},
};
constexpr int kPresets = int(sizeof(presets) / sizeof(presets[0]));
}
