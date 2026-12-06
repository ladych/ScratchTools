# Pflichtenheft: ScratchTools

Stand: 06.12.2026 · v0.2 (Kapitel 1 freigegeben und umgesetzt) · Alex

Je Effekt ein Kapitel, in der Reihenfolge aus dem Lastenheft (Abschnitt 3). Ein Kapitel entsteht nach dem Grillen und wird erst nach Alex' Freigabe umgesetzt. Die Anforderungen Q-01 bis Q-07 und die Vorgaben E-01 bis E-09 aus dem Lastenheft gelten für jedes Plugin und werden hier nicht wiederholt.

Prioritäten: **Muss** = Teil der ersten Version des Plugins, **Soll** = geplant, aber verschiebbar, **Kann** = spätere Version.

---

## 1 Tuner

Grillen: 05./06.12.2026. Vorbild ReaTune, aber nur das Stimmgerät.

### 1.1 Zielbestimmung

Ein chromatisches Stimmgerät für E-Gitarre und E-Bass bis hinunter zum 5-Saiter-Bass in G# (G#0, etwa 26 Hz) und tiefer. Es zeigt die nächstliegende Note und die Abweichung auf ±0,1 Cent genau. Das Signal läuft unverändert durch, auf Wunsch stumm geschaltet.

**Abgrenzung:** keine Tonhöhenkorrektur, keine Stimmungs-Presets (Kann, später), keine Polyphonie (ein Ton zur Zeit).

### 1.2 Funktionale Anforderungen

| ID | Anforderung | Priorität |
| --- | --- | --- |
| F-TU-01 | Erkennt die Grundfrequenz eines einzelnen Tons und zeigt die nächstliegende Note der gleichstufigen Stimmung mit Oktave, international mit Kreuzen: C, C#, D, D#, E, F, F#, G, G#, A, A#, B; z. B. „E2“, „G#0“ | Muss |
| F-TU-02 | Genauigkeit: Abweichung eines stehenden Tons auf ±0,1 Cent genau (Nachweis in 1.6) | Muss |
| F-TU-03 | **Kammerton** A4 einstellbar von 420 bis 460 Hz in Schritten von 0,1 Hz, Standard 440 Hz | Muss |
| F-TU-04 | **Tiefste Note** wählbar von E0 (20,6 Hz) bis E2 in Halbtonschritten, Standard E1 (41,2 Hz). Fenstergröße und Überlappung der Analyse ergeben sich daraus automatisch; je tiefer, desto träger die Anzeige. Töne darunter werden nicht angezeigt | Muss |
| F-TU-05 | **Messkanal** bei Stereo: Summe, Links, Rechts; Standard Summe. Mono-Spuren werden unterstützt (dann ohne Wahl) | Muss |
| F-TU-06 | **Stumm**: schaltet den Ausgang stumm; Standard aus. Der Tuner misst auch stumm weiter | Muss |
| F-TU-07 | **Ansprechschwelle** (Gate) von −80 bis −20 dBFS, Standard −50 dBFS. Darunter gilt der Eingang als still | Muss |
| F-TU-08 | Ohne Signal (unter der Schwelle oder kein erkennbarer Ton) bleiben Note und Werte der letzten Messung ausgegraut stehen; vor der ersten Messung zeigt die Anzeige „–“ | Muss |
| F-TU-09 | Alle Einstellungen aus F-TU-03 bis F-TU-07 sind Plugin-Parameter: automatisierbar und mit dem Projekt gespeichert (Q-04, Q-05) | Muss |
| F-TU-10 | Sprache der Oberfläche Deutsch oder Englisch, im Plugin umschaltbar. Standard ist die Sprache des Betriebssystems, sonst Englisch. Die Wahl gilt für alle Instanzen und wird in einer Einstellungsdatei des Benutzers gespeichert, nicht im Projekt | Muss |
| F-TU-11 | Stimmungs-Presets je Instrument mit Anzeige der Zielsaite | Kann |

### 1.3 Oberfläche

Schlicht und funktional (Q-06), ungefähr 480 × 300 Pixel, von oben nach unten:

1. **Strobe:** ein waagerechtes Band mit Streifenmuster. Es steht still, wenn der Ton genau stimmt, und wandert nach rechts, wenn er zu hoch ist, nach links, wenn er zu tief ist; je größer die Abweichung, desto schneller. So werden auch Bruchteile eines Cents sichtbar.
2. **Balken:** Skala von −50 bis +50 Cent mit Markierung bei 0, ein Zeiger zeigt die Abweichung. In der Mitte darüber groß die Note mit Oktave.
3. **Zahlen:** Abweichung mit einer Nachkommastelle („+3,4 ct“) und gemessene Frequenz mit zwei Nachkommastellen („82,41 Hz“), mit dem Dezimaltrenner der Sprache.
4. **Bedienleiste:** Kammerton, Tiefste Note, Messkanal (nur bei Stereo), Ansprechschwelle, Stumm-Schalter (deutlich sichtbar, wenn aktiv), Sprache.

Grün bei höchstens ±1 Cent Abweichung, sonst neutral; ausgegraut ohne Signal (F-TU-08).

### 1.4 Verfahren

- **Tonhöhe:** McLeod Pitch Method (normalisierte quadratische Differenzfunktion, NSDF) über eine Autokorrelation per FFT, mit parabolischer Interpolation des gewählten Maximums. Die FFT kommt aus Scratch Notes (`rhythm::PowerSpectrum`) und wird für komplexe Spektren erweitert.
- **Feinmessung:** Weil die Periodenschätzung allein ±0,1 Cent nicht sicher erreicht, wird die Frequenz verfeinert: Das Signal wird mit einem komplexen Oszillator auf der grob gemessenen Frequenz gemischt und tiefpassgefiltert; die Drehgeschwindigkeit der Phase über aufeinanderfolgende Fenster ergibt die genaue Frequenz. Umgesetzt mit Blackman-Fenster und einer Ausgleichsgeraden durch die Phasen der letzten 0,5 s; ein neuer Ton (mehr als 10 Cent von der Referenz entfernt) beginnt eine neue Messung. Die volle Genauigkeit ist also etwa eine halbe Sekunde nach dem Anschlag erreicht. In den Tests liegt der größte Fehler bei 0,012 Cent.
- **Strobe:** dieselbe Phase relativ zur Sollfrequenz der Note. Das Muster wird um diese Phase verschoben, steht also genau dann still, wenn der Ton stimmt, wie bei einem echten Strobe-Tuner.
- **Fenster:** Länge vier Perioden der tiefsten Note minus einen halben Halbton (bei E1 und 48 kHz 4797 Samples, bei E0 etwa 9600), Überlappung 75 %, also eine neue Messung nach jedem Viertel-Fenster. Vier statt drei Perioden, damit der zweite Oberton bei der Feinmessung außerhalb der Hauptkeule des Blackman-Fensters liegt.
- **Gate:** RMS-Pegel des Fensters gegen die Ansprechschwelle; zusätzlich muss das NSDF-Maximum eine Mindestklarheit haben, sonst gilt der Ton als nicht erkannt.

### 1.5 Aufbau

| Teil | Ort | Aufgabe |
| --- | --- | --- |
| `tuner::NoteScale` | `src/core` | Frequenz ↔ Note, Cent, Notennamen, Kammerton |
| `tuner::PitchDetector` | `src/core` | NSDF, Interpolation, Klarheit; Fenster aus der tiefsten Note |
| `tuner::PhaseTracker` | `src/core` | Feinmessung und Strobe-Phase |
| `tuner::TunerAnalysis` | `src/core` | verbindet Gate, Detektor und Phase zu einer Messung je Fenster |
| `tuner::TunerDisplay` | `src/core` | Presenter: was die Oberfläche zeigt (Texte, Zeiger, Farbe, ausgegraut, Strobe-Versatz) |
| `tuner::TunerCore` | `src/core` | Audio-Pfad (erfüllt `dsp::AudioProcessorCore`): Messkanal wählen, Samples lock-frei in einen Ringpuffer schreiben, stumm schalten; Latenz 0 |
| `i18n::Texts` | `src/core` | Deutsch/Englisch, als Objekt injiziert statt globaler Sprache (E-04) |
| `ISettingsStore` | `src/core`, Umsetzung in der Glue | Sprache in der Einstellungsdatei |
| Plugin, Editor, Analyse-Thread | `src/plugins/Tuner` | JUCE-Glue ohne Logik (E-03) |

Die Analyse läuft **nicht im Audio-Thread**, sondern in einem eigenen Thread, solange der Editor offen ist; der Audio-Thread schreibt nur in den Ringpuffer (Q-01). Ohne offenen Editor kostet der Tuner damit fast keine Rechenzeit.

### 1.6 Abnahme

| ID | Prüfung | Nachweis |
| --- | --- | --- |
| A-TU-01 | Sinus und Sägezahn (Obertöne wie eine Saite) bei 44,1 und 48 kHz, Töne von der tiefsten Note bis E6, Abweichungen von −49 bis +49 Cent: Fehler ≤ 0,1 Cent nach dem Einschwingen | Unit-Tests mit erzeugten Signalen |
| A-TU-02 | Wie A-TU-01 mit Rauschen 40 dB unter dem Ton und mit abklingender Hüllkurve | Unit-Tests |
| A-TU-03 | Keine Oktavfehler bei Sägezahn und bei schwacher Grundschwingung (2. Oberton stärker) | Unit-Tests |
| A-TU-04 | Unter der Schwelle und bei Rauschen ohne Ton: keine Note, letzte Messung ausgegraut | Unit-Tests |
| A-TU-05 | Stumm: Ausgang ist exakt null; nicht stumm: Ausgang gleich Eingang (bitgenau) | Unit-Tests |
| A-TU-06 | Gitarre 6 (E), Gitarre 7 (G#), Bass 4 (E), Bass 5 (G#) im Vergleich mit einem Hardware- oder Strobe-Tuner | Test in Scratch Notes und REAPER unter Linux und Windows |
| A-TU-07 | pluginval ohne Fehler (Q-07) | lokal; in der CI, sobald entschieden |

### 1.7 Arbeitspakete

| AP | Inhalt | Std. |
| --- | --- | --- |
| T1 | `NoteScale`, `Texts`, Einstellungs-Interface | 2 |
| T2 | FFT übernehmen, `PitchDetector` mit Tests A-TU-01 bis 03 (grob) | 5 |
| T3 | `PhaseTracker`: Feinmessung auf ±0,1 Cent, Strobe-Phase | 4 |
| T4 | `TunerAnalysis`, `TunerDisplay`, Gate und Halten (A-TU-04) | 3 |
| T5 | `TunerCore`, Ringpuffer, stumm (A-TU-05) | 2 |
| T6 | JUCE-Glue: Parameter, Analyse-Thread, Editor, Einstellungsdatei | 5 |
| T7 | Abnahme A-TU-06/07, Fehlerbehebung | 3 |
| | **Summe** (mit 20 % Puffer 29 Std.) | **24** |
