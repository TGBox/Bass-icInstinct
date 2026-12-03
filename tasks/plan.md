# Implementierungsplan: Bass-icInstinct v1

## Overview

Ausbau des bestehenden JUCE-8-/C++20-Grundgerüsts von **Bass-icInstinct** zu einem vollwertigen, echtzeitsicheren subtraktiven Bass-Synthesizer (VST3 & Standalone) gemäß [SPEC.md](../SPEC.md) und [Statement of Intent](../docs/intent/bass-ic-instinct-v1.md). Die Umsetzung erfolgt vertikal in 8 kleinen, jeweils vollständig kompilierten und mit Catch2 getesteten Slices.

## Architecture Decisions

1. **Eigener `VoiceManager` statt reinem `juce::Synthesiser`:**
   - *Grund:* `juce::Synthesiser` unterstützt von Haus aus kein echtes Mono-Last-Note-Priority mit gehaltener Noten-Historie, Legato-Envelope-Suppressing und kontinuierlichem Portamento/Glide. Ein schlanker eigener `VoiceManager` mit festem `std::array<BassVoice, 8>` löst Mono- und 8-stimmiges Poly-Routing ohne jede Heap-Allokation.
2. **PolyBLEP-Oszillatoren + DC-kompensierte Pulsweite:**
   - *Grund:* Bandbegrenzte PolyBLEP-Wellenformen verhindern Aliasing bei hohen Harmonischen und klingen unter Pre-Filter-Drive deutlich wärmer und sauberer als naive Wellenformen, bei minimalem CPU-Bedarf. Die DC-Kompensation bei asymmetrischer PWM verhindert tieffrequente Versätze vor dem Ladder-Filter.
3. **Gezieltes 2× Oversampling in Filter-Drive und FX-Distortion:**
   - *Grund:* Nichtlineare Sättigungsstufen (`tanh`/Tube/Tape/Hard) und hohe Ladder-Resonanz erzeugen Obertöne oberhalb von Nyquist. 2× `juce::dsp::Oversampling` (nur in diesen beiden Stufen) eliminiert harsches Aliasing ohne unnötige CPU-Last in Oszillatoren oder Chorus.
4. **Linkwitz-Riley 120-Hz-Crossover im Juno-Chorus:**
   - *Grund:* Stereo-Chorus macht Bässe oft phasig oder matschig im Club/Mix. Durch Aufteilung bei ~120 Hz bleibt der Sub-Bereich strikt mono, während nur der Mitten-/Höhenbereich den breiten BBD-inspirierten Stereo-Chorus erhält.
5. **Hybride UI-Sprache & Lock-Free Visualisierung:**
   - *Grund:* Musiker erwarten vertraute Synth-Begriffe wie `Cutoff`, `Resonance` und `ADSR` auf den Reglern; gleichzeitig erfüllt die deutsche Benutzeroberfläche für Preset-Dialoge, Tooltips und Meldungen die Projekt-Richtlinien. Scope- und Meter-Daten laufen lock-frei über einen festen Ringbuffer bzw. atomare Peaks vom Audio- zum Message-Thread.

## Task List

### Phase 1: DSP-Kern & Stimmenarchitektur

- [x] **Task 1 (Slice 1):** APVTS-Parameter-Schema (50 Parameter), `PolyBlepOscillator`, `AnalogDrift`, `gainSmoothed` im Processor & Oscillator-Unit-Tests
- [ ] **Task 2 (Slice 2):** `BassVoice` & `VoiceManager` (Mono LNP + Legato + Glide, 8-Stimmen Poly, Sub-Osc, Noise, Mixer, Amp-ADSR, Pitch-Bend, Retrigger)

#### Checkpoint: Core Sound Engine (nach Task 1–2)

- [ ] Alle Unit-Tests (`PluginTests`) grün
- [ ] Debug-Build (VST3, Standalone, Tests) fehlerfrei
- [ ] Bass-Engine erzeugt saubere Mono-Legato/Glide- und Poly-Sounds

### Phase 2: Filter & Modulation

- [ ] **Task 3 (Slice 3):** `OversampledFilterStage` (2× Oversampling, Pre-Filter Drive, 12/24 dB Ladder-Filter, Keytracking, bipolare Filter-ADSR, Sub-Clean-HPF)
- [ ] **Task 4 (Slice 4):** `Lfo` (5 Wellenformen, Free Hz & Host-BPM-Sync) + Modulations-Routing (Cutoff, Pitch, PWM, Mod-Wheel CC1)

#### Checkpoint: Complete Synth Voice & Modulation (nach Task 3–4)

- [ ] Alle Unit-Tests inklusive Filter- und LFO-Tests grün
- [ ] Extremwerte (Resonance 0.95, Drive 10.0) stabil ohne NaN/Inf

### Phase 3: Effekte & Preset-Backend

- [ ] **Task 5 (Slice 5):** `BassFxChain` (2× Oversampled Tube/Tape/Hard Distortion, Juno Stereo-Chorus mit < 120 Hz Mono-Schutz, Soft-Limiter, Lock-Free Scope/Meter Tap)
- [ ] **Task 6 (Slice 6):** `FactoryPresets` (12–15 Bass-Presets) & `PresetManager` (XML-User-Presets speichern/laden/löschen)

#### Checkpoint: Complete DSP & Preset Backend (nach Task 5–6)

- [ ] Alle DSP- und Preset-Tests grün
- [ ] Vollständige Signalkette inkl. Mono-Bass-Schutz und Preset-Persistenz verifiziert

### Phase 4: Hardware-UI & Finalisierung

- [ ] **Task 7 (Slice 7):** Custom-LookAndFeel, Live-Oszilloskop, Level-Meter, Preset-Bar & vollständiger `PluginEditor` (OSC / MIX / FILTER / ENV / LFO / FX / MASTER + Keyboard-Toggle)
- [ ] **Task 8 (Slice 8):** End-to-End-Integration, Dokumentation (`README.md`, `CHANGELOG.md`), Code-Formatierung, Release-Build & vollständige Test-Verifikation

#### Checkpoint: Release Ready (nach Task 7–8)

- [ ] Alle Akzeptanzkriterien aus `SPEC.md` erfüllt
- [ ] Release-Build & `ctest` 100 % bestanden

## Risks and Mitigations

| Risk | Impact | Mitigation |
| --- | --- | --- |
| CPU-Last durch 8× per-Voice 2× Oversampling im Poly-Modus | Medium | `Oversampling` mit IIR-Halfband-Polyphase-Filtern (`filterHalfBandPolyphaseIIR`), nur für aktive Stimmen ausführen |
| Zipper-Noise / Knackser bei schnellen Parameteränderungen oder Mono-Notenwechseln | High | `SmoothedValue` auf allen kontinuierlichen Audio-Parametern; weiche Envelope-/Glide-Übergänge im Legato-Modus |
| Parameter-ID-Drift zwischen `Parameters.h`, `FactoryPresets.h` und `PluginEditor` | Medium | Zentrale `inline constexpr` Konstanten in `bassic::params`, durch Tests auf Vollständigkeit geprüft |
| FetchContent-Netzwerkabhängigkeit beim ersten CMake-Configure | Low | Lokalen `build/`-Cache wiederverwenden nach erfolgreichem Erst-Configure |

## Open Questions

- Keine — alle Designentscheidungen wurden im Interview bestätigt und in `SPEC.md` festgehalten.
