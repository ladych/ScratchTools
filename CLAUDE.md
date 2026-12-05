# Regeln für dieses Repository

- Ein Effekt nach dem anderen: erst Alex grillen, dann ein Kapitel im Pflichtenheft, erst danach implementieren. Nichts implementieren, was nicht spezifiziert ist.
- Vorgaben E-01 bis E-09 aus `docs/Lastenheft_ScratchTools.md` (Abschnitt 5): TDD mit Test-Commit vor dem Implementierungs-Commit, 100 % Abdeckung für `src/core`, Humble Object für die JUCE-Glue, Constructor Injection, kein globaler Zustand, statische DI im Audio-Pfad (`dsp::AudioProcessorCore`).
- DSP und Logik gehören nach `src/core` (ohne JUCE), die JUCE-Klassen nach `src/plugins/<Effekt>` und in `coverage-exclusions.txt`.
- Gemeinsame Bausteine erst anlegen, wenn ein Effekt sie braucht.
- Doku und Commit-Texte auf Deutsch, Code und Code-Kommentare auf Englisch, wie in Scratch Notes.
- Vor dem Push: `clang-format`, Tests, `tools/check-coverage.py` und `tools/run-clang-tidy.sh` laufen lassen.
