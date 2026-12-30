// Scope Synth - Werksklaenge. Nicht genannte Regler stehen auf Vorgabe.
// trim gleicht die Lautheit an; Werte aus "PluginTest --pegel"
#pragma once
#include <cstdint>
namespace scope {
enum Kategorie { Bass, Tasten, Zupfer, Flaechen, Leads, Streicher, Glocken, Schlagwerk, Rhythmus, Effekte, Stimmen, Gitarre, kKategorien };
inline const char* const kategorieNamen[] = {"Bass", "Tasten", "Zupfer", "Flächen", "Leads", "Streicher", "Glocken", "Schlagwerk", "Rhythmus", "Effekte", "Stimmen", "Gitarre"};
struct Preset { const char* name; Kategorie art; int engine; const char* werte; uint32_t narbenKeim; float narben; float trim; };
inline const Preset presets[] = {
    // --- Tasten
    {"Erster Kristall", Tasten, 0, "zeit1=.62 zeit2=.34 zeit4=.15 abkling=.55 hell=.62 env_r=.5 hall=.28 delay=.12 lfo1_ziel=2 lfo1_tiefe=.16 lfo1_tempo=.25", 0, 0, -0.025f},
    {"Saitenklavier", Tasten, 1, "mem1=.95 mem2=0 mem4=0 ort=.12 haerte=.62 hell=.74 abkling=.68 env_r=.32 hall=.18", 0, 0, 0.442f},
    {"Filzklavier", Tasten, 1, "mem1=.95 mem2=0 mem4=0 ort=.14 haerte=.2 hell=.55 abkling=.64 env_r=.36 hall=.3 hall_groesse=.7", 0, 0, 0.554f},
    {"Stahl E-Piano", Tasten, 2, "obja=1 obj2=.1 obj6=.25 m_charakter=-.85 haerte=.38 hell=.6 abkling=.5 env_r=.34 ort=.3 hall=.18 lfo1_ziel=11 lfo1_tiefe=.18 lfo1_tempo=.73", 0, 0, 0.156f},
    {"Glasklavier", Tasten, 2, "obja=4 obj6=.35 m_charakter=-.9 haerte=.55 hell=.75 abkling=.52 env_r=.42 hall=.32 delay=.1", 0, 0, 0.032f},
    {"Floquet Orgel", Tasten, 0, "zeit1=.75 zeit2=.75 zeit3=.333 zeit4=0 hell=.5 env_a=.12 env_r=.32 hall=.3 lfo1_ziel=1 lfo1_tiefe=.12 lfo1_tempo=.75", 0, 0, 0.022f},
    {"Kirchenkristall", Tasten, 0, "zeit1=.7 zeit2=.55 zeit4=0 schlag=.4 hell=.7 env_a=.16 env_r=.44 hall=.6 hall_groesse=.88", 0, 0, -0.170f},
    {"Spieluhr", Tasten, 2, "obja=1 obj1=-.35 obj2=.4 obj6=.3 m_charakter=-.6 haerte=.8 hell=.75 abkling=.42 env_r=.5 hall=.28", 0, 0, 0.179f},
    // --- Bass
    {"Zeitriss Bass", Bass, 0, "zeit1=.8 zeit2=.62 zeit4=.05 zeit5=.42 zeit6=.5 schlag=1 haerte=.7 hell=.75 abkling=.4 env_r=.25 drive=.35 cut=.72 filthuelle=.1 hall=.06 stimmen=1 gleiten=.18", 0, 0, 0.031f},
    {"Tiefer Takt", Bass, 0, "zeit1=.75 zeit2=.18 zeit4=.4 schlag=1 haerte=.4 hell=.35 abkling=.4 env_r=.22 drive=.25 hall=0 stimmen=1 gleiten=.12", 0, 0, 0.147f},
    {"Knurrer", Bass, 0, "zeit1=.85 zeit2=.72 zeit4=0 schlag=1 hell=.85 cut=.5 filthuelle=.24 reso=.35 env_d=.34 env_s=.45 env_r=.22 drive=.5 hall=0 stimmen=1 gleiten=.1 lfo1_ziel=2 lfo1_tiefe=.3 lfo1_tempo=.4", 0, 0, 0.025f},
    {"Gummiband", Bass, 1, "mem1=.62 mem2=0 mem4=.1 ort=.32 haerte=.4 hell=.52 abkling=.42 env_r=.24 drive=.25 hall=.04", 0, 0, 0.304f},
    {"Stahlseil", Bass, 1, "mem1=.9 mem2=0 mem4=.25 ort=.1 haerte=.8 hell=.8 abkling=.55 env_r=.24 drive=.3 hall=.05", 19, .15f, 0.415f},
    {"Eindimensional", Bass, 3, "geo1=0 geo4=1 ort=.7 haerte=.45 hell=.5 abkling=.48 env_r=.24 drive=.2 hall=.04", 0, 0, 0.251f},
    {"Holzkeller", Bass, 2, "obja=2 obj1=.4 obj6=.6 m_charakter=-.8 haerte=.42 hell=.5 abkling=.68 env_r=.3 drive=.15 hall=.08", 0, 0, 0.460f},
    // --- Zupfer
    {"Kristall Zupfer", Zupfer, 0, "zeit1=.22 zeit2=.6 zeit4=0 schlag=1 haerte=.82 env_s=0 env_d=.4 env_r=.4 abkling=.45 hell=.8 delay=.25 delay_zeit=5 hall=.22", 0, 0, 0.190f},
    {"Neue Saite", Zupfer, 1, "mem1=.85 mem2=.12 mem4=.3 schlag=.9 haerte=.72 ort=.16 abkling=.62 hell=.82 env_r=.4 hall=.2", 0, 0, 0.350f},
    {"Harfe", Zupfer, 1, "mem1=.95 mem2=0 mem4=0 ort=.38 haerte=.45 hell=.7 abkling=.62 env_r=.6 hall=.35 hall_groesse=.7", 0, 0, 0.302f},
    {"Nylon", Zupfer, 1, "mem1=.9 mem2=0 mem4=0 ort=.22 haerte=.34 hell=.55 abkling=.5 env_r=.3 hall=.16", 0, 0, 0.423f},
    {"Schnarrsaite", Zupfer, 1, "mem1=.85 mem2=0 mem4=.8 ort=.07 haerte=.88 hell=.84 abkling=.55 env_r=.38 hall=.22", 88, .22f, 0.695f},
    {"Hundert Jahre", Zupfer, 1, "mem1=.8 mem2=.08 mem4=.45 mem5=.04 schlag=.95 haerte=.6 ort=.22 abkling=.58 hell=.74 env_r=.5 hall=.3", 1911, .3f, 0.336f},
    {"Verzogenes Kalimba", Zupfer, 1, "mem1=.8 mem4=.45 mem5=.06 schlag=.9 haerte=.5 ort=.45 abkling=.42 hell=.6 env_r=.55 hall=.25 delay=.15", 5, .5f, 0.400f},
    {"Neonregen", Zupfer, 0, "zeit1=.6 zeit2=.66 zeit4=0 schlag=1 haerte=.8 hell=.85 cut=.5 filthuelle=.38 reso=.3 env_s=0 env_d=.32 env_r=.36 delay=.45 delay_zeit=5 delay_fb=.6 hall=.3", 0, 0, 0.283f},
    // --- Flaechen
    {"Eislicht", Flaechen, 0, "zeit1=.66 zeit2=.62 zeit3=.68 zeit4=.3 schlag=.3 env_a=.5 env_r=.68 hell=.72 abkling=.62 hall=.55 hall_groesse=.86 lfo1_ziel=3 lfo1_tiefe=.14 lfo1_tempo=.12 lfo2_ziel=7 lfo2_tiefe=.4 lfo2_tempo=.2", 0, 0, 0.176f},
    {"Warmes Medium", Flaechen, 0, "zeit1=.6 zeit2=.38 zeit4=.05 schlag=.2 hell=.45 cut=.62 env_a=.52 env_r=.66 hall=.45 hall_groesse=.8 m_bewegung=.45 lfo1_ziel=9 lfo1_tiefe=.14 lfo1_tempo=.15", 0, 0, -0.037f},
    {"Polarlicht", Flaechen, 0, "zeit1=.55 zeit2=.7 zeit4=0 schlag=.2 hell=.62 cut=.68 reso=.3 env_a=.58 env_r=.72 hall=.6 hall_groesse=.9 delay=.25 delay_zeit=7 lfo1_ziel=9 lfo1_tiefe=.3 lfo1_tempo=.1 lfo2_ziel=2 lfo2_tiefe=.3 lfo2_tempo=.22", 0, 0, -0.050f},
    {"Aus dem Rauschen", Flaechen, 0, "zeit1=.36 zeit2=.5 zeit3=.35 zeit4=.1 schlag=0 rauschen=.55 haerte=.7 env_a=.42 env_r=.62 abkling=.45 hall=.45 hall_groesse=.8", 0, 0, 0.156f},
    {"Raumzeitwelle", Flaechen, 3, "geo1=.3 geo2=-.2 geo3=.25 geo6=.45 schlag=.25 rauschen=.6 haerte=.55 env_a=.48 env_r=.68 abkling=.65 hall=.5 hall_groesse=.85", 0, 0, -0.035f},
    {"Atmende Saiten", Flaechen, 3, "geo1=0 geo3=.3 geo4=1 schlag=.1 rauschen=.55 haerte=.35 hell=.6 env_a=.55 env_r=.68 abkling=.72 hall=.5 hall_groesse=.8", 0, 0, -0.158f},
    {"Glasnebel", Flaechen, 2, "obja=4 objb=0 obj4=.4 obj6=0 m_charakter=-.6 schlag=.1 rauschen=.55 haerte=.5 env_a=.55 env_r=.7 abkling=.7 hall=.55 hall_groesse=.85 lfo1_ziel=4 lfo1_tiefe=.5 lfo1_tempo=.12", 0, 0, -0.300f},
    // --- Leads
    {"Floquet Lead", Leads, 0, "zeit1=.8 zeit2=.6 zeit4=.1 schlag=.8 hell=.8 env_a=.08 env_r=.3 drive=.3 stimmen=1 gleiten=.16 delay=.25 delay_zeit=5 hall=.2 lfo1_ziel=10 lfo1_tiefe=.1 lfo1_tempo=.77", 0, 0, -0.002f},
    {"Kristallflöte", Leads, 0, "zeit1=.65 zeit2=.05 zeit4=.3 schlag=.1 rauschen=.28 haerte=.75 hell=.55 env_a=.2 env_r=.34 stimmen=1 gleiten=.1 hall=.35 lfo1_ziel=10 lfo1_tiefe=.1 lfo1_tempo=.76", 0, 0, 0.136f},
    {"Splitter", Leads, 0, "zeit1=.85 zeit2=.8 zeit3=.2 zeit4=0 schlag=1 hell=.95 cut=.72 reso=.4 drive=.55 env_r=.28 stimmen=1 gleiten=.2 delay=.2 hall=.15 lfo1_ziel=2 lfo1_tiefe=.35 lfo1_tempo=.62", 0, 0, 0.036f},
    {"Oktavsprung", Leads, 0, "zeit1=.8 zeit2=.5 zeit4=.05 zeit5=.5 zeit6=.5 schlag=.8 hell=.75 env_r=.3 drive=.2 stimmen=1 delay=.3 hall=.2", 0, 0, 0.011f},
    // --- Streicher
    {"Kristall Ensemble", Streicher, 0, "zeit1=.62 zeit2=.7 zeit4=0 schlag=.1 hell=.66 cut=.74 env_a=.4 env_r=.5 hall=.4 hall_groesse=.75 lfo1_ziel=10 lfo1_tiefe=.09 lfo1_tempo=.75 lfo2_ziel=2 lfo2_tiefe=.12 lfo2_tempo=.5", 0, 0, 0.080f},
    {"Cello aus Zeit", Streicher, 0, "zeit1=.6 zeit2=.62 zeit4=0 schlag=.2 rauschen=.15 haerte=.8 hell=.55 cut=.62 env_a=.3 env_r=.38 hall=.28 stimmen=1 gleiten=.15 lfo1_ziel=10 lfo1_tiefe=.1 lfo1_tempo=.74", 0, 0, 0.253f},
    {"Rostiger Bogen", Streicher, 1, "mem1=.95 mem2=0 mem4=.4 schlag=0 strich=.62 ort=.2 abkling=.55 hell=.7 env_a=.3 env_r=.4 hall=.35 lfo1_ziel=10 lfo1_tiefe=.09 lfo1_tempo=.76", 77, .15f, -0.024f},
    {"Gestrichenes Glas", Streicher, 2, "obja=4 obj6=0 schlag=0 strich=.6 ort=.3 abkling=.62 env_a=.42 env_r=.6 hall=.5 hall_groesse=.8", 0, 0, -0.174f},
    // --- Glocken
    {"Klangschale", Glocken, 2, "obja=0 obj6=.4 schlag=.85 haerte=.45 abkling=.6 hell=.75 env_r=.72 hall=.3", 0, 0, -0.032f},
    {"Gläserner Gong", Glocken, 2, "obja=3 objb=4 obj4=.45 obj2=.3 obj5=.25 schlag=.9 haerte=.5 abkling=.58 env_r=.7 hall=.4 hall_groesse=.75", 0, 0, 0.063f},
    {"Weinglasspiel", Glocken, 2, "obja=4 obj6=.4 schlag=.9 haerte=.65 abkling=.52 hell=.8 env_r=.62 hall=.35 delay=.2 delay_zeit=5", 0, 0, -0.011f},
    {"Röhrenglocke", Glocken, 2, "obja=1 obj1=.4 obj6=.45 haerte=.6 abkling=.66 hell=.68 env_r=.75 hall=.45 hall_groesse=.8", 0, 0, -0.056f},
    {"Biegsamer Stahl", Glocken, 2, "obja=1 obj3=-.45 obj5=.6 schlag=1 haerte=.6 abkling=.52 env_r=.55 delay=.2 hall=.3 lfo1_ziel=3 lfo1_tiefe=.12 lfo1_tempo=.4", 0, 0, -0.003f},
    {"Vierte Dimension", Glocken, 3, "geo1=.5 geo3=.3 geo4=.55 schlag=.85 haerte=.6 ort=.35 abkling=.62 hell=.7 env_r=.66 hall=.35", 0, 0, 0.061f},
    {"Kugelwelt", Glocken, 3, "geo1=.34 geo2=.8 geo3=.4 geo4=.35 schlag=.9 haerte=.75 ort=.4 abkling=.68 hell=.8 env_r=.7 hall=.4", 0, 0, 0.006f},
    // --- Schlagwerk
    {"Riesenmarimba", Schlagwerk, 2, "obja=2 obj1=.55 obj2=-.2 schlag=1 haerte=.4 abkling=.62 env_r=.6 hall=.25", 0, 0, 0.253f},
    {"Fellpauke", Schlagwerk, 3, "geo1=.1667 geo5=.4 schlag=1 haerte=.35 ort=.45 abkling=.42 hell=.5 env_r=.6 hall=.25", 0, 0, 0.213f},
    {"Raumkick", Schlagwerk, 3, "geo1=.12 geo5=1 schlag=1 haerte=.55 ort=0 abkling=.24 hell=.35 env_r=.45 drive=.4 hall=.05", 0, 0, 0.037f},
    {"Hyperbolische Trommel", Schlagwerk, 3, "geo1=.1667 geo2=-.85 geo5=.35 schlag=1 haerte=.55 ort=.3 abkling=.46 env_r=.5 hall=.25", 0, 0, 0.064f},
    {"Sieben D", Schlagwerk, 3, "geo1=1 geo2=-.4 geo3=.5 geo5=.4 schlag=1 haerte=.7 ort=.6 abkling=.55 hell=.75 env_r=.5 delay=.3 delay_zeit=7 hall=.35", 0, 0, -0.042f},
    {"Blechdose", Schlagwerk, 2, "obja=3 obj1=-.7 obj3=.2 obj5=.3 obj6=.9 schlag=1 haerte=.85 abkling=.26 hell=.8 env_r=.4 hall=.12", 0, 0, 0.439f},
    {"Woodblock", Schlagwerk, 2, "obja=2 obj6=.8 schlag=1 haerte=.8 abkling=.45 hell=.7 env_r=.45 hall=.15", 0, 0, 0.338f},
    // --- Rhythmus
    {"Gebrochene Uhr", Rhythmus, 0, "zeit1=.7 zeit2=.55 zeit3=.5 zeit4=.4 zeit5=.62 zeit6=-.29 schlag=.9 haerte=.8 abkling=.35 env_r=.35 delay=.35 delay_zeit=5 delay_fb=.55 hall=.25 lfo1_ziel=6 lfo1_form=4 lfo1_tiefe=.5 lfo1_tempo=.6", 0, 0, 0.348f},
    {"Stotterkristall", Rhythmus, 0, "zeit1=.75 zeit2=.65 zeit4=0 schlag=.6 hell=.75 env_r=.35 hall=.25 delay=.3 delay_zeit=5 delay_fb=.5 lfo1_ziel=11 lfo1_form=3 lfo1_tiefe=.95 lfo1_tempo=.795 lfo2_ziel=9 lfo2_tiefe=.3 lfo2_tempo=.25", 0, 0, 0.037f},
    {"Quintmaschine", Rhythmus, 0, "zeit1=.8 zeit2=.5 zeit4=.1 zeit5=.7 zeit6=.2917 schlag=.8 hell=.7 cut=.7 reso=.2 env_r=.3 delay=.25 hall=.2 lfo1_ziel=9 lfo1_form=2 lfo1_tiefe=.3 lfo1_tempo=.72", 0, 0, 0.196f},
    {"Pulsierender Raum", Rhythmus, 3, "geo1=.1 geo4=.9 geo3=.2 schlag=.5 rauschen=.6 haerte=.6 abkling=.55 env_r=.5 hall=.35 delay=.25 lfo1_ziel=11 lfo1_form=2 lfo1_tiefe=.9 lfo1_tempo=.73 lfo2_ziel=1 lfo2_form=4 lfo2_tiefe=.2 lfo2_tempo=.65", 0, 0, 0.079f},
    // --- Effekte
    {"Selbstheilend", Effekte, 1, "mem1=.28 mem2=.62 mem3=.55 mem4=.55 mem5=.45 mem6=.5 schlag=1 haerte=.55 abkling=.6 hell=.78 delay=.2 hall=.3", 0, 0, 0.174f},
    {"Kurz vor dem Bruch", Effekte, 1, "mem1=.16 mem2=.8 mem4=.9 mem5=.7 schlag=1 haerte=.85 ort=.35 abkling=.5 hell=.85 drive=.45 delay=.2 hall=.2", 4242, .85f, 0.160f},
    {"Körperwandler", Effekte, 2, "obja=1 objb=2 obj4=.5 obj6=.6 schlag=.95 abkling=.55 lfo1_ziel=4 lfo1_tiefe=1 lfo1_form=5 lfo1_tempo=.35 delay=.25 hall=.25 env_r=.5", 0, 0, 0.232f},
    {"Saite wird Kugel", Effekte, 3, "geo1=.15 geo4=.2 schlag=.9 haerte=.7 ort=.25 abkling=.6 hell=.78 env_r=.55 lfo1_ziel=1 lfo1_tiefe=.3 lfo1_tempo=.12 hall=.3 delay=.15", 0, 0, 0.104f},
    {"Portal", Effekte, 3, "geo1=.6 geo2=-.6 geo3=.6 geo6=.9 schlag=.6 rauschen=.65 haerte=.6 env_a=.5 env_r=.75 abkling=.72 hall=.7 hall_groesse=.95 delay=.3 delay_zeit=7 lfo1_ziel=1 lfo1_tiefe=.7 lfo1_tempo=.08", 0, 0, -0.177f},
    {"Zeitsturz", Effekte, 0, "zeit1=.7 zeit2=.7 zeit3=.6 zeit4=.2 zeit5=.8 zeit6=-1 schlag=.8 env_a=.2 env_r=.6 hell=.7 delay=.5 delay_zeit=3 delay_fb=.75 hall=.5 lfo1_ziel=6 lfo1_tiefe=1 lfo1_tempo=.15 lfo2_ziel=5 lfo2_tiefe=.5 lfo2_tempo=.25", 0, 0, 0.484f},
    // --- Stimmen
    {"Erste Stimme", Stimmen, 4, "stim1=.5 stim3=.4 stim4=.28 schlag=0 env_a=.2 env_r=.36 hell=.62 hall=.3 lfo1_ziel=10 lfo1_tiefe=.13 lfo1_tempo=.76", 0, 0, 0.164f},
    {"Warmer Chor", Stimmen, 4, "stim1=.42 stim2=.06 stim3=.25 stim4=.35 stim5=.85 schlag=0 env_a=.4 env_r=.52 hell=.55 hall=.5 hall_groesse=.8 lfo1_ziel=1 lfo1_tiefe=.16 lfo1_tempo=.12", 0, 0, 0.154f},
    {"Engelschor", Stimmen, 4, "stim1=.5 stim2=-.16 stim3=.15 stim4=.5 stim5=1 schlag=0 env_a=.48 env_r=.66 hell=.72 hall=.65 hall_groesse=.92 lfo1_ziel=1 lfo1_tiefe=.3 lfo1_tempo=.1", 0, 0, 0.165f},
    {"Mönche", Stimmen, 4, "stim1=.25 stim2=.18 stim3=.6 stim4=.2 stim5=.6 schlag=0 env_a=.38 env_r=.55 hell=.45 hall=.55 hall_groesse=.95 lfo1_ziel=1 lfo1_tiefe=.22 lfo1_tempo=.08", 0, 0, 0.140f},
    {"Solo Sopran", Stimmen, 4, "stim1=.55 stim2=-.12 stim3=.32 stim4=.25 schlag=0 env_a=.24 env_r=.4 hell=.7 stimmen=1 gleiten=.17 hall=.45 hall_groesse=.75 lfo1_ziel=10 lfo1_tiefe=.18 lfo1_tempo=.77", 0, 0, 0.338f},
    {"Flüstern", Stimmen, 4, "stim1=.5 stim3=.3 stim4=1 schlag=0 env_a=.25 env_r=.45 hell=.7 hall=.4 delay=.2 lfo1_ziel=1 lfo1_tiefe=.8 lfo1_form=5 lfo1_tempo=.6", 0, 0, 0.657f},
    {"Riese erwacht", Stimmen, 4, "stim1=.4 stim2=.8 stim3=.75 stim4=.35 stim5=.25 schlag=.3 env_a=.3 env_r=.5 hell=.75 drive=.2 hall=.45 hall_groesse=.85 lfo1_ziel=1 lfo1_tiefe=.6 lfo1_tempo=.25", 0, 0, 0.102f},
    {"Insektenschwarm", Stimmen, 4, "stim1=.6 stim2=-.95 stim3=.8 stim4=.3 stim5=.9 schlag=0 env_a=.2 env_r=.4 hell=.95 hall=.3 delay=.2 lfo1_ziel=11 lfo1_tiefe=.5 lfo1_tempo=.95 lfo2_ziel=1 lfo2_tiefe=.7 lfo2_form=5 lfo2_tempo=.55", 0, 0, 0.202f},
    {"Sprechender Gong", Stimmen, 4, "stim1=.4 stim4=.1 stim6=1 obja=3 schlag=1 haerte=.6 abkling=.66 env_r=.68 hell=.85 hall=.4 lfo1_ziel=1 lfo1_tiefe=.9 lfo1_tempo=.4", 0, 0, 0.528f},
    {"Singende Schale", Stimmen, 4, "stim1=.45 stim4=.2 stim6=.65 stim5=.3 obja=0 schlag=.9 haerte=.5 abkling=.7 env_r=.7 hell=.8 hall=.45 hall_groesse=.8 lfo1_ziel=1 lfo1_tiefe=.4 lfo1_tempo=.18", 0, 0, 0.278f},
    {"Wah Gitarre", Stimmen, 4, "stim1=.2 stim3=.8 stim4=0 stim6=1 obja=1 m_charakter=0 schlag=1 haerte=.85 abkling=.5 env_r=.3 hell=1 drive=.35 delay=.2 hall=.15 lfo1_ziel=1 lfo1_tiefe=.7 lfo1_tempo=.62", 0, 0, 0.075f},
    {"Vokal Bass", Bass, 4, "stim1=.3 stim2=.35 stim3=.9 stim4=0 schlag=.3 env_r=.22 hell=.85 drive=.45 hall=0 stimmen=1 gleiten=.13 lfo1_ziel=1 lfo1_tiefe=.55 lfo1_tempo=.62", 0, 0, -0.040f},
    {"Roboter", Stimmen, 4, "stim1=.5 stim3=1 stim4=0 schlag=0 env_r=.2 hell=1 drive=.4 reso=.2 cut=.9 stimmen=1 delay=.2 hall=.1 lfo1_ziel=1 lfo1_form=4 lfo1_tiefe=1 lfo1_tempo=.7", 0, 0, 0.006f},
    {"Plappermaul", Rhythmus, 4, "stim1=.5 stim2=-.1 stim3=.7 stim4=.1 schlag=.5 env_r=.25 hell=.8 delay=.3 delay_zeit=5 hall=.15 lfo1_ziel=1 lfo1_form=4 lfo1_tiefe=1 lfo1_tempo=.78 lfo2_ziel=11 lfo2_form=2 lfo2_tiefe=.8 lfo2_tempo=.78", 0, 0, 0.164f},
    {"Vokal Lead", Leads, 4, "stim1=.6 stim2=-.1 stim3=.8 stim4=.1 schlag=.2 env_a=.08 env_r=.3 hell=.85 drive=.3 stimmen=1 gleiten=.18 delay=.25 hall=.2 lfo1_ziel=10 lfo1_tiefe=.13 lfo1_tempo=.77 rad_ziel=1 rad_tiefe=-.6", 0, 0, -0.001f},
    // --- Saite
    {"Stahlsaiten", Zupfer, 5, "ks1=.5 ks2=0 schlag=.9 haerte=.7 ort=.18 abkling=.6 hell=.82 env_r=.38 hall=.2", 0, 0, 0.131f},
    {"Zwölfsaitig", Zupfer, 5, "ks1=.52 ks2=.05 ks4=.75 ks5=1 ks6=.35 schlag=.9 haerte=.75 ort=.14 abkling=.62 hell=.85 env_r=.42 hall=.26", 0, 0, 0.023f},
    {"Sitarwelt", Zupfer, 5, "ks1=.6 ks2=.42 ks4=.6 ks5=.5833 ks6=.2 schlag=1 haerte=.85 ort=.06 abkling=.62 hell=.9 env_r=.5 hall=.3 lfo1_ziel=10 lfo1_tiefe=.08 lfo1_tempo=.68", 0, 0, -0.295f},
    {"Drahtbass", Bass, 5, "ks1=.4 ks2=.4 schlag=1 haerte=.6 ort=.2 abkling=.55 hell=.68 env_r=.22 drive=.3 hall=.03", 0, 0, -0.037f},
    {"Wachsender Bass", Bass, 5, "ks1=.45 ks2=.75 schlag=1 haerte=.8 abkling=.55 hell=.8 cut=.6 filthuelle=.16 reso=.25 env_s=.75 env_r=.22 drive=.45 hall=.03 stimmen=1", 0, 0, -0.268f},
    {"Lebende Saite", Flaechen, 5, "ks1=.5 ks2=.7 ks4=.6 ks5=1 ks6=.5 schlag=.7 haerte=.8 abkling=.6 hell=.72 env_a=.4 env_r=.62 hall=.5 hall_groesse=.8 lfo1_ziel=1 lfo1_tiefe=.3 lfo1_tempo=.12 lfo2_ziel=17 lfo2_tiefe=.3 lfo2_tempo=.2", 0, 0, -0.303f},
    {"Quintenwald", Flaechen, 5, "ks1=.42 ks2=.6 ks4=.9 ks5=.5833 ks6=.6 schlag=.5 haerte=.55 abkling=.65 hell=.62 env_a=.5 env_r=.68 hall=.55 hall_groesse=.86 lfo1_ziel=2 lfo1_ziel2=9 lfo1_tiefe=.3 lfo1_tiefe2=.2 lfo1_tempo=.1", 0, 0, -0.327f},
    {"Glasfäden", Glocken, 5, "ks1=1 ks2=.1 ks4=.4 ks5=1 schlag=.9 haerte=.85 ort=.3 abkling=.62 hell=.9 env_r=.62 hall=.4 delay=.2", 0, 0, -0.043f},
    {"Ewiger Bogen", Streicher, 5, "ks1=.45 ks2=.3 schlag=0 strich=.6 ort=.3 abkling=.6 hell=.75 env_a=.34 env_r=.42 hall=.4 lfo1_ziel=10 lfo1_tiefe=.1 lfo1_tempo=.76", 0, 0, -0.321f},
    {"Karplus Snare", Schlagwerk, 5, "ks1=.6 ks3=1 schlag=1 haerte=.95 abkling=.34 hell=.95 env_s=0 env_d=.33 env_r=.3 hall=.15", 0, 0, 0.261f},
    {"Papiertrommel", Schlagwerk, 5, "ks1=.3 ks3=.35 schlag=1 haerte=.7 abkling=.4 hell=.75 env_s=0 env_d=.4 env_r=.35 hall=.2", 0, 0, 0.346f},
    {"Zersetzung", Effekte, 5, "ks1=.7 ks2=.8 ks4=.7 ks5=-.4167 ks6=.8 schlag=.9 haerte=.8 abkling=.6 hell=.85 env_r=.6 delay=.3 hall=.4 lfo1_ziel=3 lfo1_tiefe=.7 lfo1_form=11 lfo1_tempo=.3 lfo2_ziel=5 lfo2_tiefe=.7 lfo2_form=10 lfo2_tempo=.4", 0, 0, -0.247f},
    // --- mit den neuen LFOs
    {"Vokaltanz", Rhythmus, 4, "stim1=.5 stim3=.7 stim4=.1 schlag=.2 env_r=.3 hell=.8 drive=.2 hall=.25 delay=.25 delay_zeit=5 lfo1_ziel=1 lfo1_form=10 lfo1_sync=5 lfo1_tiefe=1 lfo2_ziel=11 lfo2_form=8 lfo2_sync=8 lfo2_tiefe=.7 lfo3_ziel=2 lfo3_form=1 lfo3_sync=2 lfo3_tiefe=.45", 0, 0, 0.214f},
    {"Wesen im Wandel", Stimmen, 4, "stim1=.45 stim3=.4 stim4=.3 stim5=.6 schlag=0 env_a=.4 env_r=.6 hell=.65 hall=.5 hall_groesse=.85 lfo1_ziel=2 lfo1_form=5 lfo1_tiefe=.7 lfo1_tempo=.3 lfo2_ziel=1 lfo2_form=13 lfo2_tiefe=.5 lfo2_tempo=.18 lfo3_ziel=3 lfo3_tiefe=.5 lfo3_tempo=.25 lfo4_ziel=4 lfo4_form=1 lfo4_tiefe=.4 lfo4_tempo=.15", 0, 0, 0.170f},
    {"Herzschlag", Rhythmus, 3, "geo1=.2 geo4=.8 geo3=.2 schlag=.6 rauschen=.55 haerte=.5 abkling=.5 env_r=.5 hall=.35 lfo1_ziel=11 lfo1_ziel2=9 lfo1_form=12 lfo1_sync=5 lfo1_tiefe=.95 lfo1_tiefe2=.3 lfo2_ziel=2 lfo2_tiefe=.4 lfo2_sync=1", 0, 0, 0.201f},
    {"Kristalltreppe", Rhythmus, 0, "zeit1=.78 zeit2=.55 zeit4=.05 zeit6=0 schlag=.7 hell=.75 env_r=.35 hall=.25 delay=.3 lfo1_ziel=3 lfo1_form=10 lfo1_sync=5 lfo1_tiefe=.65 lfo2_ziel=2 lfo2_form=7 lfo2_sync=8 lfo2_tiefe=.5 lfo3_ziel=11 lfo3_form=8 lfo3_sync=10 lfo3_tiefe=.6", 0, 0, 0.192f},
    // --- Gitarre: Akkord greifen, der Rest passiert von selbst
    {"Lagerfeuer", Gitarre, 6, "gitarre=1 strum=7 strum_zeit=.35 git1=.25 git4=.35 git6=.35 schlag=.85 haerte=.6 ort=.3 abkling=.5 hell=.6 env_r=.4 hall=.12", 0, 0, -0.016f},
    {"Strandgitarre", Gitarre, 6, "gitarre=1 strum=6 strum_zeit=.32 git1=.1 git4=.3 git6=.3 schlag=.85 haerte=.72 ort=.24 abkling=.5 hell=.64 env_r=.38 hall=.16", 0, 0, -0.049f},
    {"Von Hand", Gitarre, 6, "gitarre=1 strum=3 strum_zeit=.42 git1=.12 git4=.4 git6=.4 schlag=.9 haerte=.68 ort=.26 abkling=.54 hell=.62 env_r=.42 hall=.16", 0, 0, -0.051f},
    {"Langsame Ballade", Gitarre, 5, "strum=8 strum_zeit=.62 ks1=.42 ks2=0 ks4=.15 schlag=.8 haerte=.5 ort=.28 abkling=.66 hell=.72 env_r=.48 hall=.35 hall_groesse=.75", 0, 0, 0.199f},
    {"Nylon gezupft", Gitarre, 6, "gitarre=0 strum=11 strum_zeit=.2 git1=.1 git4=.4 git6=.3 schlag=.85 haerte=.45 ort=.4 abkling=.52 hell=.6 env_r=.45 hall=.24", 0, 0, -0.065f},
    {"Zupfregen", Gitarre, 5, "strum=12 strum_zeit=.2 ks1=.55 ks2=.05 ks4=.3 ks5=1 schlag=.85 haerte=.7 ort=.15 abkling=.58 hell=.82 env_r=.45 hall=.35 delay=.25 delay_zeit=5", 0, 0, 0.186f},
    {"Kingston", Gitarre, 6, "gitarre=3 strum=9 strum_zeit=.16 git1=.2 git4=.1 git6=.2 schlag=.9 haerte=.6 ort=.4 abkling=.45 hell=.58 env_r=.25 hall=.12 delay=.2 delay_zeit=5 delay_fb=.45", 0, 0, 0.102f},
    {"Funkhand", Gitarre, 6, "gitarre=3 strum=10 strum_zeit=.12 git1=.05 git4=.05 git5=.08 git6=.4 schlag=1 haerte=.8 ort=.2 abkling=.45 hell=.68 env_r=.22 hall=.06", 0, 0, -0.180f},
    {"Zwölfsaiter", Gitarre, 5, "strum=6 strum_zeit=.38 ks1=.52 ks2=0 ks4=.7 ks5=1 ks6=.3 schlag=.85 haerte=.72 ort=.15 abkling=.6 hell=.84 env_r=.4 hall=.24", 0, 0, 0.168f},
    {"Verzerrter Riff", Gitarre, 6, "gitarre=4 strum=1 strum_zeit=.08 git1=.1 git4=.05 git5=.72 git6=.4 schlag=1 haerte=.75 ort=.14 abkling=.55 hell=.62 env_r=.26 hall=.08", 0, 0, -0.183f},
    {"Endlose Gitarre", Gitarre, 5, "strum=3 strum_zeit=.68 ks1=.5 ks2=.68 ks4=.5 ks5=1 ks6=.45 schlag=.7 haerte=.7 abkling=.6 hell=.7 env_a=.18 env_r=.6 hall=.5 hall_groesse=.85 delay=.2 lfo1_ziel=17 lfo1_tiefe=.3 lfo1_tempo=.18", 0, 0, -0.245f},
    // --- Gitarrenmodell, von Hand gespielt
    {"Western Fingerstil", Gitarre, 6, "gitarre=1 git1=.1 git4=.5 git6=.35 schlag=.85 haerte=.48 ort=.34 abkling=.55 hell=.6 env_r=.46 hall=.2", 0, 0, -0.051f},
    {"Konzertgitarre", Gitarre, 6, "gitarre=0 git1=.05 git4=.45 git6=.3 schlag=.85 haerte=.42 ort=.38 abkling=.54 hell=.62 env_r=.45 hall=.28 hall_groesse=.7", 0, 0, 0.049f},
    {"Jazzclub", Gitarre, 6, "gitarre=2 git1=.3 git4=.15 git5=.06 git6=.2 schlag=.85 haerte=.42 ort=.5 abkling=.5 hell=.52 env_r=.34 hall=.18", 0, 0, -0.128f},
    {"Glasklar", Gitarre, 6, "gitarre=3 git1=0 git4=.15 git5=.02 git6=.25 schlag=.85 haerte=.66 ort=.3 abkling=.56 hell=.68 env_r=.4 hall=.26 delay=.16 delay_zeit=5 lfo1_ziel=11 lfo1_tiefe=.14 lfo1_tempo=.72", 0, 0, -0.053f},
    {"Palm Mute", Gitarre, 6, "gitarre=4 git1=.1 git2=.62 git4=0 git5=.66 git6=.4 schlag=1 haerte=.8 ort=.1 abkling=.5 hell=.62 env_r=.22 hall=.05", 0, 0, 0.042f},
    {"Lead Gitarre", Leads, 6, "gitarre=4 git1=.1 git4=0 git5=.86 git6=.3 schlag=1 haerte=.68 ort=.22 abkling=.72 hell=.6 env_r=.32 stimmen=1 hall=.2 delay=.24 delay_zeit=5 rad_ziel=10 rad_tiefe=0 lfo1_ziel=10 lfo1_tiefe=.09 lfo1_tempo=.74", 0, 0, -0.171f},
    {"Blues Crunch", Leads, 6, "gitarre=3 git1=.2 git4=.05 git5=.5 git6=.35 schlag=1 haerte=.62 ort=.34 abkling=.6 hell=.58 env_r=.32 hall=.16", 0, 0, -0.172f},
    {"Gitarrenbass", Bass, 6, "gitarre=2 git1=.35 git4=0 git5=.12 git6=.3 schlag=1 haerte=.45 ort=.36 abkling=.55 hell=.5 env_r=.26 hall=.02", 0, 0, -0.216f},
};
constexpr int kPresets = int(sizeof(presets) / sizeof(presets[0]));
}
