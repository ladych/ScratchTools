# Lastenheft: ScratchTools

**Status:** v0.1, Rahmen für die ganze Suite; die einzelnen Effekte werden erst nach dem Grillen spezifiziert
**Stand:** 05.12.2026
**Projekttyp:** Nebenprojekt, Entwicklung mit KI-Unterstützung
**Grundlagen:** Scratch Notes (`ladych/ScratchNotes`), Drum Programmer (`ladych/DrumProgrammer`), beide JUCE/C++

---

## 1. Projektübersicht

### 1.1 Zielsetzung
ScratchTools ist eine Sammlung schlichter, funktionaler Effekt-Plugins, in erster Linie für die Effektketten von Scratch Notes (AP12, F-FX-01). Sie sollen das Aufnehmen von E-Gitarre und E-Bass ohne fremde Plugins möglich machen: stimmen, Klang formen, Boxen simulieren, Dynamik bearbeiten. REAPER dient als zweiter Host zum Testen.

### 1.2 Auftraggeber / Entwickler
Einzelentwickler (Alex), Hobby-/Nebenprojekt. Code wird mit KI-Unterstützung geschrieben; die Qualitätsregeln aus Abschnitt 5 sichern das ab. Wartbarkeit, Erweiterbarkeit und wenige Fehler gehen vor Geschwindigkeit.

### 1.3 Vorgehen
Ein Effekt nach dem anderen, in der Reihenfolge aus Abschnitt 3. Für jeden Effekt:
1. **Grillen:** Anforderungen mit Alex klären (Vorbild, Parameter, Grenzen, GUI).
2. **Spezifizieren:** eigenes Kapitel im Pflichtenheft mit Anforderungs-IDs.
3. **Implementieren:** test-first, erst danach.
4. **Abnehmen:** in Scratch Notes und REAPER unter Linux und Windows.

---

## 2. Technischer Stack

| Bereich | Wahl | Begründung |
|---|---|---|
| Framework | **JUCE 8** (C++), als Submodul in `external/JUCE` | gleiche Version wie Scratch Notes |
| Sprache | **C++20** | wie Scratch Notes |
| Plugin-Format | **VST3**; CLAP vielleicht später | Scratch Notes hostet VST3 |
| Plattformen | **Linux und Windows** (x86_64) | wie Scratch Notes |
| Build | CMake mit Presets, Ninja | aus Scratch Notes übernommen |
| CI | GitHub Actions, Linux und Windows; VST3s als Artefakt | aus Scratch Notes übernommen |
| Tests | GoogleTest / GoogleMock, Coverage mit gcovr | aus Scratch Notes übernommen |
| Lizenz | **AGPLv3** | wie Scratch Notes; mit JUCE (AGPLv3) und dem VST3-SDK vereinbar |

---

## 3. Die Plugins

Ein eigenes VST3 pro Effekt, kein Sammel-Plugin. Die Spalte „Vorbild“ ist der Ausgangspunkt fürs Grillen, keine Festlegung.

| # | Plugin | Vorbild | Status |
|---|---|---|---|
| 1 | Tuner | ReaTune, nur Stimmgerät | umgesetzt (Pflichtenheft Kapitel 1); Abnahme A-TU-06 in Scratch Notes und REAPER offen |
| 2 | Parametrischer EQ | ReaEQ | Grillen offen |
| 3 | IR-Loader | Nadir (STL Tones), aber mit frei wählbarer Anzahl gemischter IRs | Grillen offen |
| 4 | Limiter/Kompressor | – | Grillen offen |
| 5 | Multiband-Kompressor | – (baut auf Nr. 4 auf) | Grillen offen |
| 6 | Drum Programmer | eigenes Projekt `ladych/DrumProgrammer` | am Ende entscheiden, ob nötig |

---

## 4. Nicht-funktionale Anforderungen (für alle Plugins)

| ID | Anforderung |
|---|---|
| Q-01 | Echtzeitfähig: im Audio-Thread keine Allokation, keine Locks, keine Ausnahmen, keine Datei- oder Konsolen-Ausgabe |
| Q-02 | Läuft mit Blöcken von 1 bis 4096 Samples, auch wechselnd (Scratch Notes nutzt höchstens 512), und Abtastraten von 44,1 bis 192 kHz |
| Q-03 | Meldet seine Latenz dem Host; Effekte ohne Lookahead haben die Latenz 0 |
| Q-04 | Zustand (alle Parameter, bei Bedarf Dateipfade) wird gespeichert und wiederhergestellt, auch über Versionen hinweg |
| Q-05 | Parameter sind im Host automatisierbar und ändern sich ohne Knacksen (geglättet) |
| Q-06 | Schlichte, funktionale GUI ohne aufwendiges Styling; alle Werte auch als Zahl ablesbar und eingebbar |
| Q-07 | Läuft ohne Absturz durch einen Plugin-Validator (pluginval) |

---

## 5. Entwicklungsvorgaben

Die Vorgaben E-01 bis E-09 gelten wie im Pflichtenheft von Drum Programmer und Scratch Notes, angepasst an Plugins:

| ID | Vorgabe | Umsetzung in ScratchTools |
|---|---|---|
| E-01 | TDD | Red-Green-Refactor; Test-Commit vor Implementierungs-Commit; Testnamen nennen die Anforderungs-ID |
| E-02 | 100 % Abdeckung | Zeilen und Branches für alles in `src/core` (und weitere Logik-Bibliotheken); CI-Gate `tools/check-coverage.py` |
| E-03 | Humble Object | Die JUCE-Klassen eines Plugins (`AudioProcessor`, Editor) enthalten keine Logik und stehen begründet in `coverage-exclusions.txt` |
| E-04 | IoC, Constructor Injection | keine Singletons, kein globaler Zustand; Abhängigkeiten kommen über den Konstruktor |
| E-05 | Composition Root | je Plugin genau eine Stelle, an der der Objektgraph verdrahtet wird: die Plugin-Klasse bzw. `createPluginFilter()` |
| E-06 | Abstraktionen nach außen | Dateisystem (IRs), Uhr und Ähnliches hinter Interfaces, damit Tests ohne Host und Dateien laufen |
| E-07 | DI im Echtzeit-Pfad | Das DSP eines Effekts erfüllt das Concept `dsp::AudioProcessorCore` und wird der JUCE-Glue als Template-Parameter übergeben: keine virtuellen Aufrufe pro Sample |
| E-08 | Clean Code | clang-format, clang-tidy, Warnungen als Fehler (`-Wall -Wextra -Werror` bzw. `/W4 /WX`), Funktionen in der Regel unter 30 Zeilen |
| E-09 | Werkzeuge | GoogleTest/GoogleMock über CTest; Sanitizer-Builds (Address+Undefined, Thread) in CI |

### 5.1 Aufbau des Repositorys

| Pfad | Inhalt |
|---|---|
| `src/core/` | `stools_core`: DSP und Logik aller Plugins, reines C++20 ohne JUCE, vollständig getestet |
| `src/plugins/<Effekt>/` | je Effekt die JUCE-Glue, gebaut mit `stools_add_plugin` (`cmake/ScratchToolsPlugin.cmake`) |
| `tests/` | Unit-Tests, gleiche Ordnerstruktur wie `src/` |
| `docs/` | Lastenheft, Pflichtenheft (entsteht mit dem ersten Effekt) |

Weil `stools_core` kein JUCE braucht, laufen Tests, Coverage und Sanitizer ohne JUCE und dessen Systembibliotheken. Gemeinsame Bausteine (Filter, Hüllkurven, Pegelmessung, Parameter-Glättung) entstehen dort, sobald ein Effekt sie braucht, nicht auf Vorrat.

---

## 6. Offene Fragen

Werden beim Grillen des jeweiligen Effekts entschieden:
- Mono, Stereo oder beides je Plugin (Scratch Notes verarbeitet zwei Kanäle)
- Gemeinsamer Parameter-/Zustands-Baustein für die JUCE-Glue, sobald der zweite Effekt ihn braucht
- pluginval in der CI (Q-07)
- Release-Pakete (Zip je Plattform oder Installer)

---

## 7. Out of Scope (vorerst)

- AU, AAX, VST2, LV2; macOS
- Instrumente/Synthesizer (außer eventuell dem Drum Programmer)
- Aufwendig gestaltete GUIs, Skins, Presets-Browser
