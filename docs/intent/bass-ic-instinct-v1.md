# Statement of Intent — Bass-icInstinct v1

- **Ergebnis (Outcome):** Ausbau des bestehenden JUCE-8-/C++20-Grundgerüsts von **Bass-icInstinct** zu einem warmen, druckvollen, analog-inspirierten subtraktiven Bass-Synthesizer (Moog/SH-101/Juno-Charakter) als VST3- und Standalone-Plugin.
- **Nutzer (User):** Musikproduzenten (primär für eigene Produktionen in der DAW), die ohne Menü-Tauchen schnell charakterstarke, durchsetzungsfähige Bass-Sounds (Electronic, Synthwave, Pop, House) schrauben wollen.
- **Warum jetzt:** Das Projekt-Grundgerüst (CMake, JUCE 8, Catch2, APVTS) existiert bereits, erzeugt aktuell aber nur einen einfachen 8-stimmigen Sinus-Ton.
- **Erfolgskriterium (Success):**
  - Das Plugin kompiliert sauber als VST3 & Standalone unter CMake/MSVC.
  - Es klingt dank bandbegrenzter PolyBLEP-Oszillatoren, 2×-Oversampling in Filter/Drive, Sub-Mono-Schutz und Analog-Drift/Phase-Retrigger direkt musikalisch.
  - Es bietet 12–15 sofort spielbare Factory-Presets sowie XML-User-Preset-Verwaltung (Speichern/Laden/Löschen).
  - Es besteht echtzeitsichere Catch2-Unit-Tests (DSP, Parameter-Glättung, Voice-Logik, FX, Preset- & APVTS-Persistenz).
- **Rahmenbedingungen (Constraints):**
  - Strikt echtzeitsicherer Audio-Thread (`processBlock` / `renderNextBlock` ohne Heap-Allokationen, Locks oder I/O).
  - `juce::SmoothedValue` auf kontinuierlichen Audio-Parametern gegen Zipper-Noise.
  - APVTS-XML-State-Persistenz (`getStateInformation` / `setStateInformation`).
  - Hybride UI-Sprache: internationale Synth-Fachbegriffe auf Reglern (Cutoff, Resonance, Drive, ADSR, Glide, LFO), deutsche Texte in Dialogen, Tooltips, Preset-Verwaltung und Meldungen.
  - Englische Quellcode-Identifier/Kommentare und Formatierung gemäß `.clang-format`.
- **Bewusst Out of Scope (nicht in v1):**
  - Freie Modulations-Matrix
  - Hard-Sync-, FM- oder Wavetable-Synthese
  - Integrierter Arpeggiator oder Step-Sequencer
  - MIDI-Learn per Rechtsklick
  - Delay-, Reverb- oder 3-Band-EQ-Effektrack
  - Interaktiv per Maus ziehbare grafische Filter- oder ADSR-Kurveneditoren
  - MPE-Unterstützung
  - macOS-/AU-Paketierung und Code-Signing

---

## Vereinbarter Architektur-Überblick für v1

1. **Stimmenarchitektur:** Umschaltbar **Mono** (Last-Note-Priority, Legato & Glide/Portamento) und **Poly** (8 Stimmen).
2. **Oszillatoren & Mixer:** 2 Band-limited PolyBLEP-Oszillatoren (Saw, Pulse+PWM, Triangle, Sine; Osc 2 mit Oktave, Semitone & Fine-Detune) + dedizierter Sub-Oszillator (-1/-2 Okt., Sine/Square/Triangle) + Noise + Mixer + umschaltbares **Phase-Retrigger / Analog-Drift**.
3. **Filter & Sättigung (2× Oversampling):** Moog-Style Ladder-Filter (12/24 dB Lowpass, Resonanz, Pre-Filter Drive, Keytracking, bipolare Filter-ADSR) + separater Sub-Clean-HPF/Low-Cut am Ausgang.
4. **Modulation:** Fest verdrahtet — Amp-ADSR, Filter-ADSR (bipolar), 1 Tempo-Sync-LFO (Ziele: Cutoff, Pitch, PWM), Velocity (Amp & Filter), Pitch-Bend & Mod-Wheel (CC1).
5. **Effekte & Master:** Sättigung/Distortion (Tube/Tape/Hard, 2× Oversampling), Juno-Style Stereo-Chorus mit **Bass-Mono-Schutz (< 120 Hz)**, Output-Soft-Limiter & Master-Gain.
6. **UI & Presets:** Hardware-inspiriertes Custom-LookAndFeel mit klar gruppierten Sektionen (`OSC` / `MIX` / `FILTER` / `ENV` / `LFO` / `FX` / `MASTER`), Live-Oszilloskop & Output-Meter, Preset-Browser (12–15 Factory-Presets + XML-User-Presets) und ein-/ausblendbare Bildschirm-Klaviatur.
