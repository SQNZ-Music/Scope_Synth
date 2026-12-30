# Recherche: woher die sieben Klangerzeugungen kommen

Stand: 29. Dezember 2026

## 1. Zeitkristall

**Physik.** Ändert sich ein Medium überall gleichzeitig, bleibt die Wellenzahl erhalten, die Frequenz nicht. Pulsiert es periodisch, entstehen Impulslücken: Wellen nahe der halben Taktfrequenz wachsen exponentiell. Für Luftschall wurde das 2025 im Labor gemessen, mit der stärksten Übertragung bei der halben Modulationsfrequenz ([arXiv 2505.07160](https://arxiv.org/pdf/2505.07160)). Zeitliche Grenzflächen und ihre Frequenzsprünge sind auch an mechanischen Balken beobachtet ([arXiv 2501.09989](https://arxiv.org/pdf/2501.09989)).

**Umsetzung.** 96 Moden, deren Steifigkeit gemeinsam mit `2 f0` pulsiert. Die Tonhöhe kommt vom Takt. Eine Pulsform mit Obertönen öffnet auch höhere Lücken. Eine energieabhängige Dämpfung begrenzt das Wachstum. Ein Zeitriss schaltet die Steifigkeit aller Moden schlagartig um.

**Eigene Zutat, keine Physik:** die Begrenzung und der Regler Wettbewerb.

## 2. Gedächtnis

**Physik.** Elastisch-plastische Federn mit Fließgrenze, dazu Schädigung durch plastische Arbeit und Risse, die sich im Takt öffnen und schließen. Verwandte Modelle für Hysterese mit nachlassender Steifigkeit beschreibt [arXiv 0901.1448](https://arxiv.org/pdf/0901.1448).

**Umsetzung.** Kette mit bis zu 167 Federn je Stimme. Die Schädigung landet in einer Landkarte aus 64 Tonhöhen und 64 Orten, die alle Stimmen teilen und die im Projekt gespeichert wird.

**Vereinfacht:** ein eindimensionaler Körper; die Ausbreitung auf Nachbartöne ist gestaltet, nicht gemessen.

## 3. Objekt

**Verfahren.** Klänge von Schlägen lassen sich als Summe gedämpfter Schwingungen beschreiben. Hochauflösende Verfahren wie ESPRIT sind dafür üblich ([Reissell und Pai 2007](https://repository.gatech.edu/entities/publication/13209b31-967f-4430-aad7-040b891cac4a), [Sirdey u. a.](https://hal.archives-ouvertes.fr/hal-00881725)). Hier arbeitet eine schrittweise Anpassung: stärkste Linie suchen, Frequenz und Abklingen bestimmen, abziehen, wiederholen.

**Umsetzung.** Aus bis zu 64 Schwingungen wird ein Dämpfungsgesetz `a + b f²` geschätzt. Jede Note verkleinert oder vergrößert den Körper nach diesem Gesetz.

**Grenzen:** Aus einem Mono-Sample lassen sich Form und Trefferort nicht eindeutig bestimmen. Die Wirkung von „Ort“ ist angenommen. Gut geeignet sind einzelne Schläge, weniger ganze Loops oder Gesang.

## 4. Geometrie

**Physik.** Eigenfrequenzen des Laplace-Beltrami-Operators auf einem geodätischen Ball in 1 bis 7 Dimensionen, mit Krümmung von hyperbolisch bis kugelförmig. Eine hyperbolische Trommel wurde 2022 als elektrische Schaltung nachgebaut ([Lenggenhager u. a.](https://www.nature.com/articles/s41467-022-32042-4)).

**Umsetzung.** `Tools/geometrie_tabelle.py` berechnet 20.400 Eigenwerte vorab. Es prüft sie an Bessel-Nullstellen, an der exakten Lösung in drei Dimensionen und an der Veröffentlichung: Eine bestimmte Mode ist flach die vierte, hyperbolisch die sechste.

**Eigene Zutat:** Harmonie, sowie Näherungen für den Trefferort und die Lautstärke der Moden.

## 5. Stimme

**Physik.** Der Raum von den Stimmlippen bis zu den Lippen ist ein Rohr mit wechselndem Querschnitt, seine Resonanzen sind die Formanten. Die Zielwerte sind Mediane männlicher Sprecher aus dem Kiel Corpus ([Pätzold und Simpson 1997](https://www.ipds.uni-kiel.de/kjk/pub_exx/aipuk32/mpas.pdf)). Dass Kosinus-Anteile der Rohrform die Formanten verschieben, geht auf Schroeder und Mermelstein (1967) zurück ([Übersicht](https://arxiv.org/pdf/2111.00868)).

**Umsetzung.** `Tools/stimm_tabelle.py` sucht für U, O, A, E und I die Rohrform zu den Zielwerten. Das Plugin berechnet daraus die Eigenfrequenzen von 32 Kammern und führt den Klang durch acht Resonatoren. Die Quelle ist ein Stimmlippenpuls. „Wesen“ verlängert oder verkürzt das Rohr.

**Vereinfacht:** Nasenraum, Konsonanten und Rückwirkung auf die Stimmlippen fehlen. Die Vokale sind um 25 % überdeutlich gemacht. „Körper“ ersetzt die Stimmlippen durch einen schwingenden Gegenstand.

**Stand der Technik:** Stimmsynthese ist nicht neu, Dig Vox etwa verbindet Physical Modelling mit Formanten.

## 6. Saite

**Grundlage.** Der Algorithmus von Kevin Karplus und Alex Strong (1983) schickt ein Geräusch im Kreis und mittelt bei jedem Umlauf Nachbarwerte ([Erklärung](https://theory.stanford.edu/~blynn/sound/karplusstrong.html), [Karplus](https://users.soe.ucsc.edu/~karplus/digitar.html)). Mitteln ist Diffusion, deshalb wird der Ton dumpf und verklingt. Der Regler Trommel nutzt die Vorzeichen-Variante für Trommelklänge.

**Eigene Zutat.** Bei jedem Umlauf kommt `x + r x (1 - x²/A²)` dazu. Zusammen mit der Diffusion ist das die Allen-Cahn-Gleichung aus der Materialphysik: Aus Rauschen bilden sich Inseln, die langsam verschmelzen. Der Klang wächst, statt nur zu sterben. Den Gleichanteil misst das Plugin über genau eine Periode, damit die Stimmung erhalten bleibt.

**Stand der Technik:** Karplus-Strong gibt es in vielen Plugins, Reaktions-Diffusion als Wavetable in UMWELT. Beides in einer Saitenschleife haben wir nicht gefunden.

## 7. Gitarre

**Saiten.** Je Saite ein Wellenleiter mit zwei Schwingungsebenen. Die Steifigkeit der E-Gitarrensaiten folgt den Werten nach Zollner ([Tabelle 1](https://www.ce.cit.tum.de/fileadmin/w00cgn/mmk/Lehre/Musikalische_Akustik/PDF/1048.pdf)), sie wächst mit jedem Bund. Für Stahl- und Nylonsaiten akustischer Gitarren diente [Roberts 2015](https://orca.cardiff.ac.uk/id/eprint/80117/1/2015robertswhphd.pdf) als Größenordnung. Die Kraft am Steg einer ideal gezupften Saite ist eine Pulswelle, deren Breite der Anschlagort bestimmt.

**Korpus.** 48 Resonanzen. Die unteren liegen, wo Messungen sie finden: Luft um 100 Hz, Decke um 180 bis 223 Hz, Dipole zwischen 250 und 450 Hz ([ISMA 2014](http://www.conforg.fr/isma2014/cdrom/data/articles/000007.pdf), [Woodhouse 2012](https://www.lam.jussieu.fr/Publications/Articles/AAA_Woodhouse_2012.pdf)). Die oberen 40 sind nach Dichte und Güte gewählt, nicht an einem bestimmten Instrument gemessen.

**Elektrisch.** Die Lage des Tonabnehmers wirkt als Kammfilter ([Mohamad u. a. 2017](https://webspace.eecs.qmul.ac.uk/s.e.dixon/pub/2017/MohamadHarteDixon-ICASSP2017.pdf)), dazu die Resonanz mit Kabel. Der Verstärker hat drei Vorstufen mit Koppelgliedern, eine Klangregelung und eine Endstufe mit nachgebendem Netzteil, alles achtfach überabgetastet (Aufbau nach der [Übersicht von Pakarinen und Yeh](https://www.researchgate.net/publication/220386487_A_Review_of_Digital_Techniques_for_Modeling_Vacuum-Tube_Guitar_Amplifiers)). Die Box ist eine Filterkette mit dem typischen Verlauf einer 4x12, keiner bestimmten nachgemessen.

**Grenzen.** Nachhallzeiten, Tonabnehmer-Resonanzen, Verstärker und Box sind plausibel gewählt, keinem Markengerät nachgemessen. Es fehlen Flageoletts, Slides über einzelne Bünde, Rückkopplung und die Rückwirkung des Korpus auf die einzelne Saite.

## Stand der Technik bei Plugins

Am 29.12.2026 gefunden und deshalb nicht noch einmal gebaut: neuronale Synthese (SEMILLA.AI, Combobulator, VAELIS), Schrödinger-Gleichung (Entanglement), Chaos (Fragua, Kult), Reaktions-Diffusion (UMWELT), spikende Neuronen (SSNN), 3D-Physik (Anukari). Ein Instrument mit den Verfahren 1 bis 4 haben wir nicht gefunden. Das ist keine Patent- oder Markenrecherche.
