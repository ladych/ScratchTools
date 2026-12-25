# ScratchTools

Schlichte Effekt-Plugins (VST3, JUCE/C++) für Linux und Windows, in erster Linie für die Effektketten von [Scratch Notes](https://github.com/ladych/ScratchNotes).

## Stand

**Tuner** (`ScratchTools Tuner.vst3`): chromatisches Stimmgerät mit Strobe, ±0,1 Cent, Kammerton 420–460 Hz, tiefste Note E0 bis E2, Messkanal, Stumm, Ansprechschwelle, Oberfläche Deutsch/Englisch (Pflichtenheft Kapitel 1). Die Analyse läuft nur, solange das Fenster des Plugins offen ist.

Geplant, in dieser Reihenfolge: parametrischer EQ, IR-Loader, Limiter/Kompressor, Multiband-Kompressor.

## Planung

- [Lastenheft](docs/Lastenheft_ScratchTools.md)
- [Pflichtenheft](docs/Pflichtenheft_ScratchTools.md): je Effekt ein Kapitel

## Bauen

Voraussetzungen: CMake ≥ 3.22, Ninja, ein C++20-Compiler (GCC/Clang unter Linux, Visual Studio (MSVC) unter Windows). Unter Linux zusätzlich die JUCE-Abhängigkeiten:

```sh
sudo apt install libasound2-dev libjack-jackd2-dev libfreetype-dev libfontconfig1-dev \
  libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev \
  libxrandr-dev libxrender-dev libgl1-mesa-dev
```

JUCE und GoogleTest liegen als Git-Submodule unter `external/`:

```sh
git clone --recurse-submodules https://github.com/ladych/ScratchTools.git
cmake --preset release
cmake --build --preset release

# Tests
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

Die Plugins liegen danach unter `build/release/src/plugins/<Effekt>/<Effekt>_artefacts/Release/VST3/`. `-DSTOOLS_COPY_PLUGINS=ON` kopiert sie nach jedem Build in den VST3-Ordner des Benutzers (`~/.vst3` bzw. `%CommonProgramFiles%\VST3`). Die CI stellt die VST3s für Linux und Windows als Artefakte bereit.

Die Presets `coverage`, `asan` und `tsan` bauen nur `stools_core` und die Tests, ohne JUCE. `tools/check-coverage.py build/coverage` prüft die 100-%-Abdeckung.

## Lizenz

AGPLv3, siehe [LICENSE](LICENSE).
