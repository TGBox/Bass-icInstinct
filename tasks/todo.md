# Task Checklist: Bass-icInstinct v1

## Task 1: APVTS-Schema, PolyBLEP-Oszillator & Analog-Drift (Slice 1)

**Description:** Definiert das vollständige v1-APVTS-Schema mit allen 50 Parametern in `source/Parameters.h`, implementiert den bandbegrenzten `PolyBlepOscillator` und den deterministischen `AnalogDrift`, integriert beides inkl. `gainSmoothed` in `PluginProcessor` und sichert die Basis mit Catch2-Tests ab.

**Acceptance criteria:**

- [x] Alle 50 Parameter aus `SPEC.md` existieren in `source/Parameters.h` mit korrekten IDs, Ranges, Defaults und Einheiten.
- [x] `PolyBlepOscillator` liefert bandbegrenzte `Saw`, `Pulse` (DC-kompensierte PWM), `Triangle` und `Sine` ohne Heap-Allokationen.
- [x] `AnalogDrift` liefert geglättete, begrenzte Pitch-Offsets (`[-15, +15]` Cents) und gibt `0.0f` bei `driftAmount == 0.0f` zurück.
- [x] `PluginProcessor` nutzt `bassic::params::createParameterLayout()` und `SmoothedValue` für Master-Gain.

**Verification:**

- [x] Tests pass: `& $ctest --test-dir build -C Debug --output-on-failure`
- [x] Build succeeds: `& $cmake --build build --config Debug --parallel`
- [x] Manual check: Bestehende `PluginEditor`-Steuerelemente verbinden weiter fehlerfrei mit `gain`, `attack`, `decay`, `sustain`, `release`.

**Dependencies:** None

**Files likely touched:**

- `source/Parameters.h`
- `source/dsp/PolyBlepOscillator.h`
- `source/dsp/AnalogDrift.h`
- `source/PluginProcessor.h` / `source/PluginProcessor.cpp`
- `CMakeLists.txt`, `tests/CMakeLists.txt`, `tests/PluginProcessorTest.cpp`, `tests/DspOscillatorTest.cpp`

**Estimated scope:** Medium (5+ small/focused files)

---

## Task 2: VoiceManager & BassVoice (Slice 2)

**Description:** Ersetzt `SimpleSynthVoice` durch `BassVoice` (Osc 1, Osc 2 mit Oktave/Semitone/Detune, Sub-Osc, Noise, Mixer, Amp-ADSR, Velocity, Pitch-Bend, Phase-Retrigger/Free-Run) und `VoiceManager` (Mono mit Last-Note-Priority, Legato, Glide und 8-stimmiger Poly-Modus).

**Acceptance criteria:**

- [ ] Mono-Modus hält Noten-Stack (Last-Note-Priority), gleitet bei Legato/Glide weich zur Zieltonhöhe und unterdrückt Envelope-Retrigger bei Legato.
- [ ] Poly-Modus verwaltet bis zu 8 gleichzeitige Stimmen allokationsfrei via `std::array`.
- [ ] Osc 1 + Osc 2 + Sub-Osc (-1/-2 Okt.) + Noise lassen sich unabhängig mischen; Phase-Retrigger schaltet zwischen festem Phase-Reset und Free-Run um.

**Verification:**

- [ ] Tests pass: `& $ctest --test-dir build -C Debug --output-on-failure`
- [ ] Build succeeds: `& $cmake --build build --config Debug --parallel`

**Dependencies:** Task 1

**Files likely touched:**

- `source/dsp/BassVoice.h`
- `source/dsp/VoiceManager.h`
- `source/PluginProcessor.h` / `source/PluginProcessor.cpp`
- `CMakeLists.txt`, `tests/CMakeLists.txt`, `tests/VoiceManagerTest.cpp`

**Estimated scope:** Medium (5 files)

---

## Checkpoint: Core Sound Engine (Tasks 1–2)

- [ ] Alle Unit-Tests (`PluginTests`) bestehen
- [ ] Debug-Build (VST3, Standalone, Tests) ohne Fehler
- [ ] Review mit Nutzer vor Phase 2

---

## Task 3: OversampledFilterStage & Filter-ADSR (Slice 3)

**Description:** Implementiert die pro Stimme geführte 2×-oversampelte Filterstufe (`OversampledFilterStage`) mit Pre-Filter-Drive, umschaltbarem 12/24-dB-Moog-Style-Ladder-Lowpass-Filter, Keytracking, bipolarer Filter-ADSR und Velocity-to-Filter sowie dem globalen Sub-Clean-HPF (20–250 Hz) nach der Stimmensummierung.

**Acceptance criteria:**

- [ ] 12 dB und 24 dB Lowpass-Verhalten unterscheiden sich messbar im Hochfrequenz-Rolloff.
- [ ] Filter bleibt bei maximaler Resonanz (`0.95`) und maximalem Drive (`10.0`) numerisch stabil ohne NaN/Inf.
- [ ] Bipolare Filter-Envelope (`-1.0 .. +1.0`) und Sub-Clean-HPF wirken verifizierbar auf das Spektrum.

**Verification:**

- [ ] Tests pass: `& $ctest --test-dir build -C Debug --output-on-failure`
- [ ] Build succeeds: `& $cmake --build build --config Debug --parallel`

**Dependencies:** Task 2

**Files likely touched:**

- `source/dsp/OversampledFilterStage.h`
- `source/dsp/BassVoice.h`
- `source/PluginProcessor.h` / `source/PluginProcessor.cpp`
- `tests/FilterStageTest.cpp`, `tests/CMakeLists.txt`

**Estimated scope:** Medium (4–5 files)

---

## Task 4: LFO, Tempo-Sync & Modulations-Routing (Slice 4)

**Description:** Implementiert den flexiblen LFO (Sine, Triangle, Saw, Square, Sample & Hold) mit Free-Hz-Rate und Host-BPM-Sync (`AudioPlayHead::PositionInfo`) und verdrahtet die Modulationsziele Cutoff, Pitch und PWM inkl. Mod-Wheel (CC1).

**Acceptance criteria:**

- [ ] Alle 5 LFO-Wellenformen liefern erwartete Signalformen in `[-1.0, +1.0]`.
- [ ] Tempo-Sync berechnet korrekte Frequenzen aus Host-BPM und Notenwert (`1/1` bis `1/16T`) mit sicherem 120-BPM-Fallback.
- [ ] LFO-Routing moduliert Cutoff, Pitch und PWM hörbar und klickfrei; Mod-Wheel (CC1) verstärkt die Modulation musikalisch.

**Verification:**

- [ ] Tests pass: `& $ctest --test-dir build -C Debug --output-on-failure`
- [ ] Build succeeds: `& $cmake --build build --config Debug --parallel`

**Dependencies:** Task 3

**Files likely touched:**

- `source/dsp/Lfo.h`
- `source/dsp/BassVoice.h`
- `source/PluginProcessor.h` / `source/PluginProcessor.cpp`
- `tests/LfoTest.cpp`, `tests/CMakeLists.txt`

**Estimated scope:** Medium (4–5 files)

---

## Checkpoint: Complete Synth Voice & Modulation (Tasks 3–4)

- [ ] Alle Unit-Tests inklusive Filter- und LFO-Tests bestehen
- [ ] Stresstest mit schnellen Automations- und Notenwechseln stabil
- [ ] Review mit Nutzer vor Phase 3

---

## Task 5: BassFxChain, Mono-Bass-Schutz & Lock-Free Scope/Meter Tap (Slice 5)

**Description:** Implementiert die Master-Effektkette `BassFxChain` bestehend aus 2×-oversampelter Sättigung/Distortion (Tube/Tape/Hard mit Mix), Juno-Style Stereo-Chorus mit 120-Hz-Linkwitz-Riley-Mono-Maker, Output-Soft-Limiter sowie einem lock-freien Ringbuffer/Peak-Tap für Oszilloskop und Pegelanzeige.

**Acceptance criteria:**

- [ ] Tube, Tape und Hard erzeugen charakteristisch unterschiedliche Obertöne bei 2× Oversampling.
- [ ] Chorus-Ausgang unterhalb von 120 Hz hat nahe null Seitensignal-Energie (`L - R` um >= 20 dB gedämpft).
- [ ] Output-Soft-Limiter begrenzt extreme Pegelspitzen weich und verhindert Hard-Clipping/NaN.
- [ ] Audio-Thread schreibt ohne Locks/Allokationen in den Scope-/Meter-Tap.

**Verification:**

- [ ] Tests pass: `& $ctest --test-dir build -C Debug --output-on-failure`
- [ ] Build succeeds: `& $cmake --build build --config Debug --parallel`

**Dependencies:** Task 4

**Files likely touched:**

- `source/dsp/BassFxChain.h`
- `source/PluginProcessor.h` / `source/PluginProcessor.cpp`
- `CMakeLists.txt`, `tests/CMakeLists.txt`, `tests/FxChainTest.cpp`

**Estimated scope:** Medium (4 files)

---

## Task 6: Factory-Presets & XML-User-PresetManager (Slice 6)

**Description:** Erstellt 12–15 musikalische Factory-Bass-Presets (z. B. Deep Sub, Moog Funk, Juno Chorus Bass, Synthwave Rolling, Acid-ish Pluck, Reese-Warmth) sowie den `PresetManager` zum Laden, Speichern und Löschen von User-Presets als `.xml` im Benutzer-Preset-Ordner.

**Acceptance criteria:**

- [ ] Mindestens 12 charaktervolle Factory-Presets sind integriert und stellen alle 50 Parameter konsistent ein.
- [ ] `PresetManager` speichert, lädt, listet und löscht XML-User-Presets sicher außerhalb des Audio-Threads.
- [ ] Preset-Wechsel aktualisiert den APVTS-State sauber und host-konform.

**Verification:**

- [ ] Tests pass: `& $ctest --test-dir build -C Debug --output-on-failure`
- [ ] Build succeeds: `& $cmake --build build --config Debug --parallel`

**Dependencies:** Task 5

**Files likely touched:**

- `source/presets/FactoryPresets.h`
- `source/presets/PresetManager.h` / `source/presets/PresetManager.cpp`
- `source/PluginProcessor.h` / `source/PluginProcessor.cpp`
- `CMakeLists.txt`, `tests/CMakeLists.txt`, `tests/PresetManagerTest.cpp`

**Estimated scope:** Medium (5 files)

---

## Checkpoint: Complete DSP & Preset Backend (Tasks 5–6)

- [ ] Alle Backend- und DSP-Tests bestehen
- [ ] Alle Factory-Presets liefern gültige, pegelstabile Audiosignale
- [ ] Review mit Nutzer vor Phase 4

---

## Task 7: Custom Hardware-UI, Oszilloskop, Meter & Preset-Browser (Slice 7)

**Description:** Gestaltet das komplette skalierbare Custom-LookAndFeel-Interface mit den Sektionen `OSC`, `MIX`, `FILTER`, `ENV`, `LFO`, `FX`, `MASTER`, Live-Oszilloskop, Output-Level-Meter, Preset-Browser-Leiste und ein-/ausblendbarer Bildschirm-Klaviatur gemäß hybrider Sprachkonvention.

**Acceptance criteria:**

- [ ] Alle 50 APVTS-Parameter sind per Slider/Button/ComboBox-Attachment korrekt angebunden (RAII-Reihenfolge eingehalten).
- [ ] Live-Oszilloskop und Stereo-Pegelanzeige laufen flüssig im Message-Thread ohne Audio-Thread-Locking.
- [ ] Preset-Bar ermöglicht Factory-/User-Preset-Wechsel, Vor/Zurück und Speichern/Löschen mit deutschen Dialogen und Tooltips.
- [ ] Bildschirm-Klaviatur ist ein-/ausblendbar; Fenster ist sauber skalierbar (`setResizable(true, true)`).

**Verification:**

- [ ] Tests pass: `& $ctest --test-dir build -C Debug --output-on-failure`
- [ ] Build succeeds: `& $cmake --build build --config Debug --parallel`
- [ ] Manual check: Standalone-App starten und Layout, Regler-Tooltips, Oszilloskop, Preset-Wechsel und Keyboard-Toggle prüfen.

**Dependencies:** Task 6

**Files likely touched:**

- `source/ui/BassLookAndFeel.h` / `source/ui/BassLookAndFeel.cpp`
- `source/ui/OscilloscopeComponent.h`
- `source/ui/LevelMeterComponent.h`
- `source/ui/PresetBarComponent.h`
- `source/PluginEditor.h` / `source/PluginEditor.cpp`

**Estimated scope:** Medium (broken into clean UI modules, updated `CMakeLists.txt`)

---

## Task 8: Final Integration, Doku, Formatting & Release-Verifikation (Slice 8)

**Description:** Aktualisiert `README.md` und `CHANGELOG.md`, prüft Code-Qualität & `.clang-format`-Konformität, kompiliert das gesamte Projekt im Release-Modus (`VST3`, `Standalone`, `PluginTests`) und verifiziert alle Tests end-to-end.

**Acceptance criteria:**

- [ ] `README.md` und `CHANGELOG.md` dokumentieren v1-Features, Build-Befehle und Presets vollständig.
- [ ] Alle C++-Dateien entsprechen `.clang-format` und den Regeln in `.agents/rules/`.
- [ ] Release-Build (`VST3`, `Standalone`, `PluginTests`) und `ctest -C Release` laufen ohne Fehler durch.

**Verification:**

- [ ] Tests pass: `& $ctest --test-dir build -C Release --output-on-failure`
- [ ] Build succeeds: `& $cmake --build build --config Release --parallel`

**Dependencies:** Task 7

**Files likely touched:**

- `README.md`
- `CHANGELOG.md`
- Minor cleanup/formatting in `source/` and `tests/`

**Estimated scope:** Small (2–4 files)

---

## Checkpoint: Release Ready (Tasks 7–8)

- [ ] Alle Akzeptanzkriterien aus `SPEC.md` erfüllt
- [ ] Release-Build & `ctest` 100 % bestanden
- [ ] Bereit für DAW-Einsatz & Tag `v1.0.0`
