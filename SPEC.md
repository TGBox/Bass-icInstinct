# Technische Spezifikation: Bass-icInstinct v1

Diese Spezifikation beschreibt die verbindliche Architektur, das vollständige APVTS-Parameter-Schema, den Signalfluss, die Dateistruktur, Qualitäts- und Echtzeitregeln sowie die Test- und Abnahmekriterien für **Bass-icInstinct v1**.

---

## 1. Zielsetzung & Signalfluss (Objective & Signal Flow)

**Bass-icInstinct** ist ein analog-inspirierter subtraktiver Bass-Synthesizer (VST3 & Standalone) in C++20/JUCE 8 mit klarem „One-Knob-per-Function“-Bedienkonzept. Er richtet sich an Musikproduzenten in den Genres Electronic, Synthwave, Pop und House und liefert druckvolle, phasenstabile Sub- und Synth-Bässe sowie warme polyphone Bass-Layer.

### Signalfluss-Diagramm

```text
MIDI Input (Note On/Off, Velocity, Pitch Bend, Mod Wheel CC1) + Host BPM
  │
  ▼
VoiceManager (Mono: Last-Note-Priority + Legato + Glide | Poly: 8 Voices)
  │
  ▼  [Per Voice]
┌─────────────────────────────────────────────────────────────────────────┐
│ AnalogDrift (per Osc Seed)                                              │
│   ├──► Osc 1 (PolyBLEP: Saw/Pulse+PWM/Tri/Sin, Octave)                  │
│   ├──► Osc 2 (PolyBLEP: Saw/Pulse+PWM/Tri/Sin, Octave/Semi/Detune)      │
│   ├──► SubOsc (-1/-2 Oct: Sine/Square/Triangle)                         │
│   └──► Noise (White Noise)                                              │
│          │                                                              │
│          ▼                                                              │
│       Voice Mixer (osc1Level, osc2Level, subLevel, noiseLevel)          │
│          │                                                              │
│          ▼                                                              │
│   [2x Oversampling] Pre-Filter Drive ──► LadderFilter (12/24 dB LP)     │
│      (Modulated by Cutoff + Keytrack + Filter-ADSR + Vel + LFO)         │
│          │                                                              │
│          ▼                                                              │
│       Amp VCA (Amp-ADSR * Velocity-to-Amp)                              │
└─────────────────────────────────────────────────────────────────────────┘
  │
  ▼  [Stereo Bus Sum]
Sub-Clean HPF (20–250 Hz Low-Cut)
  │
  ▼
[2x Oversampling] FX Saturation / Distortion (Tube / Tape / Hard, Dry/Wet)
  │
  ▼
Juno-Style Stereo Chorus (< 120 Hz Linkwitz-Riley Mono-Maker Crossover)
  │
  ▼
Output Soft Limiter ──► Smoothed Master Gain ──► Lock-Free Scope/Meter Tap ──► Audio Out
```

---

## 2. Tech Stack & Build-Befehle (Tech Stack & Commands)

- **Sprache:** C++20 (`CMAKE_CXX_STANDARD 20`, Extensions `OFF`)
- **Framework:** JUCE `8.0.6` via CMake `FetchContent` (`juce::juce_audio_utils`, `juce::juce_dsp`)
- **Plugin-Formate:** `VST3`, `Standalone`
- **Testing:** Catch2 `v3.7.1` via CMake `FetchContent` + `ctest`
- **Compiler / Toolchain (Windows):** Visual Studio 2022 MSVC (`x64`), CMake `>= 3.22`

### Exakte PowerShell-Befehle (Windows)

Hinweis: Falls `cmake` und `ctest` nicht im System-`PATH` liegen, werden die mit Visual Studio 2022 mitgelieferten Binaries verwendet:

```powershell
$cmake = "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
$ctest = "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\ctest.exe"

# Konfigurieren (Debug mit Unit-Tests)
& $cmake -B build -G "Visual Studio 17 2022" -A x64 -DBUILD_TESTING=ON

# Kompilieren (Plugin-Targets + Tests)
& $cmake --build build --config Debug --parallel

# Unit-Tests ausführen
& $ctest --test-dir build -C Debug --output-on-failure

# Release-Build (VST3 + Standalone + Tests)
& $cmake --build build --config Release --parallel
& $ctest --test-dir build -C Release --output-on-failure
```

---

## 3. Projektstruktur (Project Structure)

```text
Bass-icInstinct/
├── SPEC.md                          → Verbindliche technische Spezifikation (dieses Dokument)
├── CMakeLists.txt                   → Haupt-Build-Konfiguration (VST3, Standalone, Tests)
├── docs/
│   └── intent/
│       └── bass-ic-instinct-v1.md   → Bestätigtes Statement of Intent
├── tasks/
│   ├── plan.md                      → Implementierungsplan & Architekturentscheidungen
│   └── todo.md                      → Geordnete Task-Checkliste mit Verifikation
├── source/
│   ├── Parameters.h                 → APVTS-Parameter-IDs, Enums & createParameterLayout()
│   ├── PluginProcessor.h / .cpp     → AudioProcessor, APVTS, Host-Sync, MIDI & Audio-Pipeline
│   ├── PluginEditor.h / .cpp        → Haupt-GUI, Layout, APVTS-Attachments, Keyboard-Toggle
│   ├── dsp/
│   │   ├── PolyBlepOscillator.h     → Bandbegrenzter PolyBLEP-Oszillator (Saw/Pulse/Tri/Sin)
│   │   ├── AnalogDrift.h            → Deterministischer, geglätteter Analog-Pitch-Drift
│   │   ├── BassVoice.h              → Einzelstimme (Osc1, Osc2, Sub, Noise, Filter, Envs)
│   │   ├── VoiceManager.h           → Mono (LNP/Legato/Glide) & Poly (8 Stimmen) Routing
│   │   ├── OversampledFilterStage.h → 2x Oversampling + Drive + 12/24dB Ladder + Sub-HPF
│   │   ├── Lfo.h                    → 5-Wellenform-LFO mit Free-Hz & Host-BPM-Sync
│   │   └── BassFxChain.h            → 2x-Oversampled Distortion, Juno Chorus (<120Hz Mono), Limiter, Tap
│   ├── presets/
│   │   ├── FactoryPresets.h         → 12–15 kuratierte Factory-Bass-Presets (APVTS XML/Werte)
│   │   └── PresetManager.h / .cpp   → Laden/Speichern/Löschen von XML-User-Presets
│   └── ui/
│       ├── BassLookAndFeel.h / .cpp → Hardware-inspiriertes Custom LookAndFeel
│       ├── OscilloscopeComponent.h  → Lock-freies Live-Oszilloskop
│       ├── LevelMeterComponent.h    → Stereo-Peak/RMS-Pegelanzeige mit Clip-Indikator
│       └── PresetBarComponent.h     → Preset-Auswahl, Vor/Zurück, Speichern/Löschen (DE)
└── tests/
    ├── CMakeLists.txt               → Catch2 Test-Target `PluginTests`
    ├── PluginProcessorTest.cpp      → Processor, APVTS-Defaults, State-Persistenz
    ├── DspOscillatorTest.cpp        → PolyBLEP-Wellenformen, PWM-DC-Freiheit, AnalogDrift
    ├── VoiceManagerTest.cpp         → Mono LNP, Legato, Glide, Poly-8, Phase-Retrigger
    ├── FilterStageTest.cpp          → 12/24dB Ladder, Resonanz-Stabilität, Env, Sub-HPF
    ├── LfoTest.cpp                  → LFO-Wellenformen, Free-Rate, Tempo-Sync-Teiler
    ├── FxChainTest.cpp              → Drive-Typen, Chorus <120Hz Mono-Check, Soft-Limiter
    └── PresetManagerTest.cpp        → Factory-Presets & XML-User-Preset-Roundtrip
```

---

## 4. Vollständiges APVTS-Parameter-Schema (50 Parameter)

Alle Parameter verwenden `juce::ParameterID(id, 1)` im APVTS-Baum `"PARAMETERS"`. Bestehende Parameter-IDs (`gain`, `attack`, `decay`, `sustain`, `release`) bleiben abwärtskompatibel erhalten.

| Nr. | Parameter-ID | Anzeige (UI) | Typ | Bereich / Optionen | Skew | Default | Einheit | Smoothing |
| ---: | --- | --- | --- | --- | ---: | --- | --- | --- |
| 1 | `voiceMode` | Mode | Choice | `Mono`, `Poly` | — | `Mono` (0) | — | Diskret |
| 2 | `legato` | Legato | Bool | `false`, `true` | — | `true` | — | Diskret |
| 3 | `glideTime` | Glide | Float | `0.0` .. `1.0` | `0.4` | `0.05` | s | Interner Slew |
| 4 | `phaseRetrigger` | Retrigger | Bool | `false`, `true` | — | `true` | — | Diskret |
| 5 | `analogDrift` | Drift | Float | `0.0` .. `1.0` | `1.0` | `0.15` | — | `SmoothedValue` |
| 6 | `osc1Wave` | Osc 1 Wave | Choice | `Saw`, `Pulse`, `Triangle`, `Sine` | — | `Saw` (0) | — | Diskret |
| 7 | `osc1Octave` | Osc 1 Oct | Int | `-2` .. `2` | — | `0` | oct | Diskret |
| 8 | `osc1PulseWidth` | Osc 1 PW | Float | `0.05` .. `0.95` | `1.0` | `0.5` | — | `SmoothedValue` |
| 9 | `osc2Wave` | Osc 2 Wave | Choice | `Saw`, `Pulse`, `Triangle`, `Sine` | — | `Saw` (0) | — | Diskret |
| 10 | `osc2Octave` | Osc 2 Oct | Int | `-2` .. `2` | — | `0` | oct | Diskret |
| 11 | `osc2Semi` | Osc 2 Semi | Int | `-12` .. `12` | — | `0` | st | Diskret |
| 12 | `osc2Detune` | Osc 2 Detune | Float | `-50.0` .. `50.0` | `1.0` | `6.0` | ct | `SmoothedValue` |
| 13 | `osc2PulseWidth` | Osc 2 PW | Float | `0.05` .. `0.95` | `1.0` | `0.5` | — | `SmoothedValue` |
| 14 | `subWave` | Sub Wave | Choice | `Sine`, `Square`, `Triangle` | — | `Sine` (0) | — | Diskret |
| 15 | `subOctave` | Sub Oct | Choice | `-1 Oct`, `-2 Oct` | — | `-1 Oct` (0) | — | Diskret |
| 16 | `osc1Level` | Osc 1 | Float | `0.0` .. `1.0` | `1.0` | `0.8` | — | `SmoothedValue` |
| 17 | `osc2Level` | Osc 2 | Float | `0.0` .. `1.0` | `1.0` | `0.5` | — | `SmoothedValue` |
| 18 | `subLevel` | Sub | Float | `0.0` .. `1.0` | `1.0` | `0.6` | — | `SmoothedValue` |
| 19 | `noiseLevel` | Noise | Float | `0.0` .. `1.0` | `1.0` | `0.0` | — | `SmoothedValue` |
| 20 | `filterSlope` | Slope | Choice | `12 dB`, `24 dB` | — | `24 dB` (1) | — | Diskret |
| 21 | `filterCutoff` | Cutoff | Float | `20.0` .. `18000.0` | `0.25` | `1200.0` | Hz | `SmoothedValue` |
| 22 | `filterResonance` | Resonance | Float | `0.0` .. `0.95` | `1.0` | `0.2` | — | `SmoothedValue` |
| 23 | `filterDrive` | Drive | Float | `1.0` .. `10.0` | `0.5` | `1.5` | — | `SmoothedValue` |
| 24 | `filterKeytrack` | Keytrack | Float | `0.0` .. `1.0` | `1.0` | `0.35` | — | `SmoothedValue` |
| 25 | `filterEnvAmount` | Env Amt | Float | `-1.0` .. `1.0` | `1.0` | `0.45` | — | `SmoothedValue` |
| 26 | `outputHpfCutoff` | Sub Clean | Float | `20.0` .. `250.0` | `0.4` | `28.0` | Hz | `SmoothedValue` |
| 27 | `attack` | Attack | Float | `0.001` .. `2.0` | `0.35` | `0.01` | s | ADSR |
| 28 | `decay` | Decay | Float | `0.005` .. `2.0` | `0.35` | `0.25` | s | ADSR |
| 29 | `sustain` | Sustain | Float | `0.0` .. `1.0` | `1.0` | `0.8` | — | ADSR |
| 30 | `release` | Release | Float | `0.005` .. `4.0` | `0.35` | `0.2` | s | ADSR |
| 31 | `filterAttack` | F. Attack | Float | `0.001` .. `2.0` | `0.35` | `0.005` | s | ADSR |
| 32 | `filterDecay` | F. Decay | Float | `0.005` .. `2.0` | `0.35` | `0.3` | s | ADSR |
| 33 | `filterSustain` | F. Sustain | Float | `0.0` .. `1.0` | `1.0` | `0.25` | — | ADSR |
| 34 | `filterRelease` | F. Release | Float | `0.005` .. `4.0` | `0.35` | `0.25` | s | ADSR |
| 35 | `velocityToAmp` | Vel -> Amp | Float | `0.0` .. `1.0` | `1.0` | `0.6` | — | Per Note |
| 36 | `velocityToFilter` | Vel -> Flt | Float | `0.0` .. `1.0` | `1.0` | `0.4` | — | Per Note |
| 37 | `lfoWave` | LFO Wave | Choice | `Sine`, `Triangle`, `Saw`, `Square`, `S&H` | — | `Triangle` (1) | — | Diskret |
| 38 | `lfoSync` | Sync | Bool | `false`, `true` | — | `false` | — | Diskret |
| 39 | `lfoRateHz` | Rate | Float | `0.05` .. `20.0` | `0.35` | `2.0` | Hz | `SmoothedValue` |
| 40 | `lfoSyncRate` | Sync Rate | Choice | `1/1`, `1/2`, `1/4`, `1/8`, `1/16`, `1/8T`, `1/16T` | — | `1/8` (3) | — | Diskret |
| 41 | `lfoToCutoff` | -> Cutoff | Float | `0.0` .. `1.0` | `1.0` | `0.0` | — | `SmoothedValue` |
| 42 | `lfoToPitch` | -> Pitch | Float | `0.0` .. `1.0` | `1.0` | `0.0` | — | `SmoothedValue` |
| 43 | `lfoToPwm` | -> PWM | Float | `0.0` .. `1.0` | `1.0` | `0.0` | — | `SmoothedValue` |
| 44 | `fxDriveType` | Drive Type | Choice | `Tube`, `Tape`, `Hard` | — | `Tube` (0) | — | Diskret |
| 45 | `fxDriveAmount` | Saturation | Float | `0.0` .. `1.0` | `1.0` | `0.15` | — | `SmoothedValue` |
| 46 | `fxDriveMix` | Drive Mix | Float | `0.0` .. `1.0` | `1.0` | `0.5` | — | `SmoothedValue` |
| 47 | `fxChorusMix` | Chorus Mix | Float | `0.0` .. `1.0` | `1.0` | `0.0` | — | `SmoothedValue` |
| 48 | `fxChorusRate` | Chorus Rate | Float | `0.1` .. `4.0` | `0.5` | `0.6` | Hz | `SmoothedValue` |
| 49 | `fxChorusDepth` | Chorus Depth | Float | `0.0` .. `1.0` | `1.0` | `0.5` | — | `SmoothedValue` |
| 50 | `gain` | Master Gain | Float | `-60.0` .. `6.0` | `1.0` | `-6.0` | dB | `SmoothedValue` |

---

## 5. Code Style & Echtzeit-Regeln (Code Style & Real-Time Safety)

- **Formatierung:** Streng nach `.clang-format` (LLVM-Basis, 4 Leerzeichen Einrückung, Allman-Braces, 100 Zeichen Zeilenlimit).
- **Sprachkonvention:** Alle Klassen, Variablen, Methoden, Dateinamen und Code-Kommentare auf **Englisch**. GUI-Regler tragen etablierte englische Fachbegriffe; Dialoge, Tooltips, Preset-Buttons und Status-/Fehlermeldungen sind auf **Deutsch**.
- **Audio-Thread-Sicherheit (`processBlock`):**
  - Immer `juce::ScopedNoDenormals noDenormals;` am Anfang von `processBlock()`.
  - Keine Heap-Allokationen (`new`, `delete`, `push_back`, `juce::String`), keine Locks/Mutexes, keine Datei-I/O, kein Logging.
  - Alle Buffer und Oversampling-Instanzen werden vollständig in `prepareToPlay()` vorallokiert.
  - Editor-Attachments in `PluginEditor.h` immer **nach** den UI-Komponenten deklarieren (RAII-Zerstörungsreihenfolge).

### Code-Beispiel (Stil-Referenz)

```cpp
namespace bassic::dsp
{
class PolyBlepOscillator
{
public:
    void prepare(double newSampleRate) noexcept
    {
        sampleRate = newSampleRate >= 1.0 ? newSampleRate : 44100.0;
        reset(0.0);
    }

    float processSample() noexcept
    {
        const double out = renderCurrentWaveform();
        phase += phaseIncrement;
        if (phase >= 1.0)
        {
            phase -= std::floor(phase);
        }
        return static_cast<float>(out);
    }
};
} // namespace bassic::dsp
```

---

## 6. Teststrategie, Grenzen & Erfolgskriterien

### Testing Strategy

- **Framework:** Catch2 v3.7.1 (`tests/PluginTests`), ausgeführt über `ctest`.
- **Modulare Testabdeckung:**
  - `PluginProcessorTest.cpp`: Alle 50 APVTS-Parameter, Defaults, `processBlock` ohne NaN/Inf, XML-State-Roundtrip.
  - `DspOscillatorTest.cpp`: PolyBLEP-Wellenformen, PWM-DC-Offset-Freiheit, Retrigger vs. Free-Run, `AnalogDrift`-Grenzen und Determinismus.
  - `VoiceManagerTest.cpp`: Mono Last-Note-Priority, Legato vs. Retrigger, Glide-Frequenzrampe, 8-Stimmen-Polyphonie, Velocity & Pitch-Bend.
  - `FilterStageTest.cpp`: 12/24 dB Ladder-Verhalten, Resonanz-Stabilität (kein Clipping/NaN bei 0.95), bipolare Filter-Envelope, Sub-Clean-HPF Dämpfung unterhalb Cutoff.
  - `LfoTest.cpp`: Alle 5 Wellenformen, Free-Rate-Frequenzgenauigkeit, Host-BPM-Sync-Teiler, Mod-Wheel-Skalierung.
  - `FxChainTest.cpp`: Tube/Tape/Hard-Sättigung, Chorus Bass-Mono-Schutz (`L - R` Energie unter 120 Hz nahe 0), Soft-Limiter-Grenzen, Lock-Free Scope/Meter-Fifo.
  - `PresetManagerTest.cpp`: Gültigkeit aller 12–15 Factory-Presets, XML-Speichern/Laden/Löschen von User-Presets im temporären Testverzeichnis.

### Boundaries

- **Always do:**
  - Tests nach jedem Slice bauen und via `ctest` grün halten.
  - Alle neuen Header/Quellen in `CMakeLists.txt` und `tests/CMakeLists.txt` sauber registrieren.
  - Parameter-Zugriffe im Audio-Thread ausschließlich atomar über `getRawParameterValue(...)` + `SmoothedValue` umsetzen.
- **Ask first:**
  - Zusätzliche externe Drittanbieter-Abhängigkeiten über JUCE 8 und Catch2 hinaus.
  - Änderungen an GitHub-CI-Workflows oder Plugin-IDs (`PLUGIN_MANUFACTURER_CODE`, `PLUGIN_CODE`) für Release-Distribution.
  - Erweiterungen über die v1-Scope-Grenzen hinaus (z. B. Mod-Matrix, Arpeggiator, MIDI-Learn).
- **Never do:**
  - Heap-Allokationen, Mutex-Locks oder Datei-I/O im Audio-Thread.
  - Löschen oder Überschreiben des `AudioProcessorValueTreeState`-Schemas ohne Migrations-/Test-Update.
  - Bestehende fehlschlagende Tests entfernen oder stummschalten, um einen grünen Build vorzutäuschen.

### Messbare Erfolgskriterien (Success Criteria)

1. **Build & Targets:** `bass_icinstinct_VST3`, `bass_icinstinct_Standalone` und `PluginTests` bauen fehlerfrei in Debug und Release.
2. **Test-Suite:** 100 % der Catch2-Tests bestehen ohne Überspringen oder gelockerte Assertions.
3. **Echtzeit- & Klangqualität:** Keine `NaN`/`Inf`-Samples bei Extremszenarien (hohe Resonanz `0.95`, maximaler Drive, schnelle Note-Bursts); Chorus-Seitensignal (`L - R`) unterhalb 120 Hz um mindestens 20 dB gedämpft; PWM ohne DC-Drift.
4. **Usability & Presets:** Alle 50 Parameter automatisierbar und per XML persistierbar; 12–15 Factory-Presets sofort ladbar; User-Presets speicher-/ladbar; GUI skalierbar mit Live-Oszilloskop, Meter und ein-/ausblendbarem Keyboard.
