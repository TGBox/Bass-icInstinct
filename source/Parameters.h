#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <memory>

namespace bassic::params
{

// Parameter IDs (stable for DAW automation and XML state persistence)
inline constexpr const char* voiceMode = "voiceMode";
inline constexpr const char* legato = "legato";
inline constexpr const char* glideTime = "glideTime";
inline constexpr const char* phaseRetrigger = "phaseRetrigger";
inline constexpr const char* analogDrift = "analogDrift";

inline constexpr const char* osc1Wave = "osc1Wave";
inline constexpr const char* osc1Octave = "osc1Octave";
inline constexpr const char* osc1PulseWidth = "osc1PulseWidth";

inline constexpr const char* osc2Wave = "osc2Wave";
inline constexpr const char* osc2Octave = "osc2Octave";
inline constexpr const char* osc2Semi = "osc2Semi";
inline constexpr const char* osc2Detune = "osc2Detune";
inline constexpr const char* osc2PulseWidth = "osc2PulseWidth";

inline constexpr const char* subWave = "subWave";
inline constexpr const char* subOctave = "subOctave";

inline constexpr const char* osc1Level = "osc1Level";
inline constexpr const char* osc2Level = "osc2Level";
inline constexpr const char* subLevel = "subLevel";
inline constexpr const char* noiseLevel = "noiseLevel";

inline constexpr const char* filterSlope = "filterSlope";
inline constexpr const char* filterCutoff = "filterCutoff";
inline constexpr const char* filterResonance = "filterResonance";
inline constexpr const char* filterDrive = "filterDrive";
inline constexpr const char* filterKeytrack = "filterKeytrack";
inline constexpr const char* filterEnvAmount = "filterEnvAmount";
inline constexpr const char* outputHpfCutoff = "outputHpfCutoff";

inline constexpr const char* attack = "attack";
inline constexpr const char* decay = "decay";
inline constexpr const char* sustain = "sustain";
inline constexpr const char* release = "release";

inline constexpr const char* filterAttack = "filterAttack";
inline constexpr const char* filterDecay = "filterDecay";
inline constexpr const char* filterSustain = "filterSustain";
inline constexpr const char* filterRelease = "filterRelease";

inline constexpr const char* velocityToAmp = "velocityToAmp";
inline constexpr const char* velocityToFilter = "velocityToFilter";

inline constexpr const char* lfoWave = "lfoWave";
inline constexpr const char* lfoSync = "lfoSync";
inline constexpr const char* lfoRateHz = "lfoRateHz";
inline constexpr const char* lfoSyncRate = "lfoSyncRate";
inline constexpr const char* lfoToCutoff = "lfoToCutoff";
inline constexpr const char* lfoToPitch = "lfoToPitch";
inline constexpr const char* lfoToPwm = "lfoToPwm";

inline constexpr const char* fxDriveType = "fxDriveType";
inline constexpr const char* fxDriveAmount = "fxDriveAmount";
inline constexpr const char* fxDriveMix = "fxDriveMix";

inline constexpr const char* fxChorusMix = "fxChorusMix";
inline constexpr const char* fxChorusRate = "fxChorusRate";
inline constexpr const char* fxChorusDepth = "fxChorusDepth";

inline constexpr const char* gain = "gain";

// Strongly typed choice enums matching AudioParameterChoice indices
enum class VoiceMode : int
{
    mono = 0,
    poly = 1
};

enum class Waveform : int
{
    saw = 0,
    pulse = 1,
    triangle = 2,
    sine = 3
};

enum class SubWaveform : int
{
    sine = 0,
    square = 1,
    triangle = 2
};

enum class FilterSlope : int
{
    db12 = 0,
    db24 = 1
};

enum class LfoWaveform : int
{
    sine = 0,
    triangle = 1,
    saw = 2,
    square = 3,
    sampleAndHold = 4
};

enum class DriveType : int
{
    tube = 0,
    tape = 1,
    hard = 2
};

/**
 * Builds the complete v1 APVTS parameter layout (50 parameters).
 */
inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    auto addFloat = [&layout](const char* id,
                              const char* name,
                              float minValue,
                              float maxValue,
                              float interval,
                              float skew,
                              float defaultValue,
                              const char* unitLabel = nullptr) {
        juce::AudioParameterFloatAttributes attrs;
        if (unitLabel != nullptr)
        {
            attrs = attrs.withLabel(unitLabel);
        }
        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID(id, 1),
            name,
            juce::NormalisableRange<float>(minValue, maxValue, interval, skew),
            defaultValue,
            attrs));
    };

    auto addChoice = [&layout](const char* id,
                               const char* name,
                               const juce::StringArray& choices,
                               int defaultIndex) {
        layout.add(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID(id, 1), name, choices, defaultIndex));
    };

    auto addBool = [&layout](const char* id, const char* name, bool defaultValue) {
        layout.add(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID(id, 1), name, defaultValue));
    };

    auto addInt = [&layout](const char* id,
                            const char* name,
                            int minValue,
                            int maxValue,
                            int defaultValue,
                            const char* unitLabel = nullptr) {
        juce::AudioParameterIntAttributes attrs;
        if (unitLabel != nullptr)
        {
            attrs = attrs.withLabel(unitLabel);
        }
        layout.add(std::make_unique<juce::AudioParameterInt>(
            juce::ParameterID(id, 1), name, minValue, maxValue, defaultValue, attrs));
    };

    // Voice & global behavior (5)
    addChoice(voiceMode, "Mode", juce::StringArray { "Mono", "Poly" }, 0);
    addBool(legato, "Legato", true);
    addFloat(glideTime, "Glide", 0.0f, 1.0f, 0.001f, 0.4f, 0.05f, "s");
    addBool(phaseRetrigger, "Retrigger", true);
    addFloat(analogDrift, "Drift", 0.0f, 1.0f, 0.01f, 1.0f, 0.15f);

    // Oscillator 1 (3)
    const juce::StringArray oscWaves { "Saw", "Pulse", "Triangle", "Sine" };
    addChoice(osc1Wave, "Osc 1 Wave", oscWaves, 0);
    addInt(osc1Octave, "Osc 1 Oct", -2, 2, 0, "oct");
    addFloat(osc1PulseWidth, "Osc 1 PW", 0.05f, 0.95f, 0.01f, 1.0f, 0.5f);

    // Oscillator 2 (5)
    addChoice(osc2Wave, "Osc 2 Wave", oscWaves, 0);
    addInt(osc2Octave, "Osc 2 Oct", -2, 2, 0, "oct");
    addInt(osc2Semi, "Osc 2 Semi", -12, 12, 0, "st");
    addFloat(osc2Detune, "Osc 2 Detune", -50.0f, 50.0f, 0.1f, 1.0f, 6.0f, "ct");
    addFloat(osc2PulseWidth, "Osc 2 PW", 0.05f, 0.95f, 0.01f, 1.0f, 0.5f);

    // Sub oscillator (2)
    addChoice(subWave, "Sub Wave", juce::StringArray { "Sine", "Square", "Triangle" }, 0);
    addChoice(subOctave, "Sub Oct", juce::StringArray { "-1 Oct", "-2 Oct" }, 0);

    // Mixer (4)
    addFloat(osc1Level, "Osc 1", 0.0f, 1.0f, 0.01f, 1.0f, 0.8f);
    addFloat(osc2Level, "Osc 2", 0.0f, 1.0f, 0.01f, 1.0f, 0.5f);
    addFloat(subLevel, "Sub", 0.0f, 1.0f, 0.01f, 1.0f, 0.6f);
    addFloat(noiseLevel, "Noise", 0.0f, 1.0f, 0.01f, 1.0f, 0.0f);

    // Filter & Output HPF (7)
    addChoice(filterSlope, "Slope", juce::StringArray { "12 dB", "24 dB" }, 1);
    addFloat(filterCutoff, "Cutoff", 20.0f, 18000.0f, 0.1f, 0.25f, 1200.0f, "Hz");
    addFloat(filterResonance, "Resonance", 0.0f, 0.95f, 0.01f, 1.0f, 0.2f);
    addFloat(filterDrive, "Drive", 1.0f, 10.0f, 0.01f, 0.5f, 1.5f);
    addFloat(filterKeytrack, "Keytrack", 0.0f, 1.0f, 0.01f, 1.0f, 0.35f);
    addFloat(filterEnvAmount, "Env Amt", -1.0f, 1.0f, 0.01f, 1.0f, 0.45f);
    addFloat(outputHpfCutoff, "Sub Clean", 20.0f, 250.0f, 0.1f, 0.4f, 28.0f, "Hz");

    // Amp Envelope (4)
    addFloat(attack, "Attack", 0.001f, 2.0f, 0.001f, 0.35f, 0.01f, "s");
    addFloat(decay, "Decay", 0.005f, 2.0f, 0.001f, 0.35f, 0.25f, "s");
    addFloat(sustain, "Sustain", 0.0f, 1.0f, 0.01f, 1.0f, 0.8f);
    addFloat(release, "Release", 0.005f, 4.0f, 0.001f, 0.35f, 0.2f, "s");

    // Filter Envelope (4)
    addFloat(filterAttack, "F. Attack", 0.001f, 2.0f, 0.001f, 0.35f, 0.005f, "s");
    addFloat(filterDecay, "F. Decay", 0.005f, 2.0f, 0.001f, 0.35f, 0.3f, "s");
    addFloat(filterSustain, "F. Sustain", 0.0f, 1.0f, 0.01f, 1.0f, 0.25f);
    addFloat(filterRelease, "F. Release", 0.005f, 4.0f, 0.001f, 0.35f, 0.25f, "s");

    // Velocity Routing (2)
    addFloat(velocityToAmp, "Vel -> Amp", 0.0f, 1.0f, 0.01f, 1.0f, 0.6f);
    addFloat(velocityToFilter, "Vel -> Flt", 0.0f, 1.0f, 0.01f, 1.0f, 0.4f);

    // LFO (7)
    addChoice(lfoWave,
              "LFO Wave",
              juce::StringArray { "Sine", "Triangle", "Saw", "Square", "S&H" },
              1);
    addBool(lfoSync, "Sync", false);
    addFloat(lfoRateHz, "Rate", 0.05f, 20.0f, 0.01f, 0.35f, 2.0f, "Hz");
    addChoice(lfoSyncRate,
              "Sync Rate",
              juce::StringArray { "1/1", "1/2", "1/4", "1/8", "1/16", "1/8T", "1/16T" },
              3);
    addFloat(lfoToCutoff, "-> Cutoff", 0.0f, 1.0f, 0.01f, 1.0f, 0.0f);
    addFloat(lfoToPitch, "-> Pitch", 0.0f, 1.0f, 0.01f, 1.0f, 0.0f);
    addFloat(lfoToPwm, "-> PWM", 0.0f, 1.0f, 0.01f, 1.0f, 0.0f);

    // FX Drive (3)
    addChoice(fxDriveType, "Drive Type", juce::StringArray { "Tube", "Tape", "Hard" }, 0);
    addFloat(fxDriveAmount, "Saturation", 0.0f, 1.0f, 0.01f, 1.0f, 0.15f);
    addFloat(fxDriveMix, "Drive Mix", 0.0f, 1.0f, 0.01f, 1.0f, 0.5f);

    // FX Chorus (3)
    addFloat(fxChorusMix, "Chorus Mix", 0.0f, 1.0f, 0.01f, 1.0f, 0.0f);
    addFloat(fxChorusRate, "Chorus Rate", 0.1f, 4.0f, 0.01f, 0.5f, 0.6f, "Hz");
    addFloat(fxChorusDepth, "Chorus Depth", 0.0f, 1.0f, 0.01f, 1.0f, 0.5f);

    // Master (1)
    addFloat(gain, "Master Gain", -60.0f, 6.0f, 0.1f, 1.0f, -6.0f, "dB");

    return layout;
}

} // namespace bassic::params
