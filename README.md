# Scope Synth

Synthesizer-Plugin mit sieben umschaltbaren Klangerzeugungen, die auf Physik beruhen statt auf Oszillatoren und Wavetables. VST3 für Mac und Windows, auf dem Mac zusätzlich Audio Unit, dazu eine eigenständige App.

![Einfache Ansicht](docs/einfach.png)

| Engine | Idee |
| --- | --- |
| **Zeitkristall** | Ein Medium pulsiert im Takt. Aus Rauschen wächst ein Ton, dessen Höhe der Takt bestimmt. |
| **Gedächtnis** | Das Material verformt sich, ermüdet und heilt. Dein Spiel hinterlässt Spuren, die im Projekt bleiben. |
| **Gitarre** | Nylon, Western, Jazz, Single Coil und Humbucker: simulierte Saiten, Korpus, Tonabnehmer, Verstärker und Box. |
| **Saite** | Karplus-Strong mit Gegenkraft: Die gezupfte Welle verklingt nicht nur, sie wächst weiter. |
| **Objekt** | Aus einem Sample wird ein schwingender Körper, den du vergrößern, verbiegen und mit einem zweiten kreuzen kannst. |
| **Geometrie** | Trommeln in 1 bis 7 Dimensionen, in flachen und gekrümmten Räumen. |
| **Stimme** | Ein berechneter Mund- und Rachenraum singt Vokale, vom Insekt bis zum Riesen. Auch ein Gong kann damit sprechen. |

![Zeitkristall](docs/zeitkristall.png)
![Gedächtnis](docs/gedaechtnis.png)
![Objekt](docs/objekt.png)
![Geometrie](docs/geometrie.png)
![Stimme](docs/stimme.png)
![Saite](docs/saite.png)
![Gitarre](docs/gitarre.png)
![E-Gitarre](docs/egitarre.png)
![LFOs](docs/lfo.png)

## Auf dem Mac bauen

Einmalig vorher `xcode-select --install`. Dann:

```sh
git clone https://github.com/SQNZ-Music/Scope_Synth.git
cd Scope_Synth
make plugin-mac
make installieren
```

Oder alles in einer Zeile, mit einem Installer auf dem Schreibtisch (holt auch spätere Aktualisierungen):

```sh
{ [ -d ~/Scope_Synth ] || git clone https://github.com/SQNZ-Music/Scope_Synth.git ~/Scope_Synth; } && cd ~/Scope_Synth && git pull && make plugin-mac && bash installer/macos.sh "$(cat VERSION)" bin ~/Desktop/Scope-Synth-macOS.pkg
```

Danach die DAW neu starten. CMake und JUCE lädt der Build bei Bedarf selbst. Die fertigen Dateien liegen auch in `bin/`.

## Windows

GitHub baut bei jeder Änderung eine Windows- und eine Mac-Fassung: [Actions](https://github.com/SQNZ-Music/Scope_Synth/actions) öffnen, den neuesten Lauf anklicken, unten bei *Artifacts* herunterladen (GitHub-Anmeldung nötig). Installation: [docs/INSTALLATION.txt](docs/INSTALLATION.txt).

Selbst bauen mit Visual Studio und CMake:

```sh
cmake -S . -B build -A x64
cmake --build build --config Release
```

## Bedienen

**Einfach** zeigt 173 Klänge nach Art sortiert und fünf Regler, die in jeder Engine dasselbe bedeuten:

| Regler | links | rechts |
| --- | --- | --- |
| Charakter | vertraut: Teiltöne stimmig, Material heil | fremd: verbogen, sprunghaft, vieldimensional |
| Farbe | dunkel | hell |
| Länge | kurz gezupft | lang ausklingend |
| Bewegung | ruhig | wandert und vibriert |
| Raum | trocken | weit |

Diese Regler verschieben den Klang nur, die Profi-Regler bleiben, wo sie sind. **Profi** zeigt alle Regler.

- **Bühne:** zeigt die laufende Simulation. Ziehen verändert zwei Regler zugleich. Bei Gedächtnis verletzt Ziehen das Material, Alt oder rechte Maustaste heilt es.
- **Sample laden:** Datei auf die Bühne ziehen, egal in welcher Engine. Am besten einzelne Schläge auf Gegenstände.
- **Audio als Anregung:** Sidechain in der DAW auf den Synth legen, „Audio“ aufdrehen, Note halten.
- **Talkbox:** Engine Stimme, „Körper“ ganz auf, „Anschlag“ auf null, „Audio“ aufdrehen, Note halten und den Vokal bewegen. Deine Sidechain-Spur spricht dann.
- **Gitarre:** Ziehen über die Saiten ändert Ort und Härte des Anschlags. Jede der sechs Saiten kann nur einen Ton, der Synth verteilt deine Noten wie eine Greifhand. Mit „Stimmen: 1“ werden gebunden gespielte Töne zu Hammer-on und Pull-off.
- **Strumming (Engines Gitarre und Saite):** Akkord greifen, der Synth macht daraus einen Gitarrengriff und schlägt die Saiten nacheinander an. „Abschlag“, „Aufschlag“ und „Ab und auf“ spielen einmal je Griff, die übrigen Muster laufen im Songtakt (4/4), solange du hältst. „Griff: Wie gespielt“ nimmt genau deine Töne. Der Griff braucht mindestens drei verschiedene Töne. „Griff: Powerchord“ braucht nur eine Taste und ist für verzerrte Klänge gedacht. Um Akkorde zu erkennen, sammelt der Synth 20 ms lang Tasten, so viel später setzt der Ton ein.
- **LFOs:** Sechs Stück mit je zwei Zielen und 15 Wellenformen, frei oder im Songtakt. **Rechtsklick auf einen Regler** verbindet ihn mit einem LFO oder dem Modulationsrad, ein weißer Punkt zeigt die Bewegung. In das Kurvenfeld kannst du eine eigene Wellenform zeichnen.
- **Strich:** Der Ort entscheidet mit, welcher Teilton anspricht. Wie bei einer echten Saite kann statt des Grundtons ein Flageolett kommen.
- **Doppelklick** auf einen Regler stellt die Vorgabe her.
- Ein geladener Klang bringt sein eigenes Material mit und ersetzt das aktuelle. Eigenes vorher speichern.

## Aufbau

| Pfad | Inhalt |
| --- | --- |
| `Source/Klang.h` | Klangkern ohne Abhängigkeiten |
| `Source/Modell.h`, `Source/Analyse.h` | Material, Körper, Sample-Analyse |
| `Source/Gitarre.h` | Gitarrenmodelle, Korpus, Tonabnehmer, Verstärker |
| `Source/Strum.h` | Gitarrengriffe und Schlagmuster |
| `Source/Parameter.h`, `Source/Presets.h` | Regler und Werksklänge |
| `Source/Plugin.*`, `Source/Oberflaeche.*` | Plugin und Oberfläche |
| `Tests` | Messungen am Klangkern (`make test`) und Plugin-Test |
| `docs/Recherche.md` | Quellen, Verfahren und wo vereinfacht wurde |

Neue Version veröffentlichen: Nummer in `VERSION` ändern und einen Tag wie `v0.1.0` hochladen. Die Pakete hängen danach am Release.

## Lizenzen Dritter

[JUCE](https://juce.com) steht unter AGPLv3 oder einer kommerziellen Lizenz. Wer das Plugin weitergibt, braucht eines von beiden. Schriften: Instrument Sans und Unbounded unter der SIL Open Font License (`Fonts/`).
