#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "Parameters.h"
#include "PluginProcessor.h"

#include <array>
#include <cmath>

TEST_CASE("PluginAudioProcessor initializes with expected name and v1 parameter schema",
          "[processor]")
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    PluginAudioProcessor processor;

    REQUIRE(processor.getName() == "Bass-icInstinct");
    REQUIRE(processor.acceptsMidi());

    const std::array<const char*, 50> allParamIds {
        bassic::params::voiceMode,       bassic::params::legato,
        bassic::params::glideTime,       bassic::params::phaseRetrigger,
        bassic::params::analogDrift,     bassic::params::osc1Wave,
        bassic::params::osc1Octave,      bassic::params::osc1PulseWidth,
        bassic::params::osc2Wave,        bassic::params::osc2Octave,
        bassic::params::osc2Semi,        bassic::params::osc2Detune,
        bassic::params::osc2PulseWidth,  bassic::params::subWave,
        bassic::params::subOctave,       bassic::params::osc1Level,
        bassic::params::osc2Level,       bassic::params::subLevel,
        bassic::params::noiseLevel,      bassic::params::filterSlope,
        bassic::params::filterCutoff,    bassic::params::filterResonance,
        bassic::params::filterDrive,     bassic::params::filterKeytrack,
        bassic::params::filterEnvAmount, bassic::params::outputHpfCutoff,
        bassic::params::attack,          bassic::params::decay,
        bassic::params::sustain,         bassic::params::release,
        bassic::params::filterAttack,    bassic::params::filterDecay,
        bassic::params::filterSustain,   bassic::params::filterRelease,
        bassic::params::velocityToAmp,   bassic::params::velocityToFilter,
        bassic::params::lfoWave,         bassic::params::lfoSync,
        bassic::params::lfoRateHz,       bassic::params::lfoSyncRate,
        bassic::params::lfoToCutoff,     bassic::params::lfoToPitch,
        bassic::params::lfoToPwm,        bassic::params::fxDriveType,
        bassic::params::fxDriveAmount,   bassic::params::fxDriveMix,
        bassic::params::fxChorusMix,     bassic::params::fxChorusRate,
        bassic::params::fxChorusDepth,   bassic::params::gain
    };

    for (const char* id : allParamIds)
    {
        REQUIRE(processor.apvts.getParameter(id) != nullptr);
    }

    REQUIRE(processor.apvts.getRawParameterValue(bassic::params::gain)->load()
            == Catch::Approx(-6.0f));
    REQUIRE(processor.apvts.getRawParameterValue(bassic::params::attack)->load()
            == Catch::Approx(0.01f));
    REQUIRE(processor.apvts.getRawParameterValue(bassic::params::voiceMode)->load()
            == Catch::Approx(0.0f));
    REQUIRE(processor.apvts.getRawParameterValue(bassic::params::osc1Wave)->load()
            == Catch::Approx(0.0f));
    REQUIRE(processor.apvts.getRawParameterValue(bassic::params::filterCutoff)->load()
            == Catch::Approx(1200.0f));
    REQUIRE(processor.apvts.getRawParameterValue(bassic::params::filterSlope)->load()
            == Catch::Approx(1.0f));
    REQUIRE(processor.apvts.getRawParameterValue(bassic::params::phaseRetrigger)->load()
            == Catch::Approx(1.0f));
    REQUIRE(processor.apvts.getRawParameterValue(bassic::params::analogDrift)->load()
            == Catch::Approx(0.15f));
    REQUIRE(processor.apvts.getRawParameterValue(bassic::params::lfoSync)->load()
            == Catch::Approx(0.0f));
    REQUIRE(processor.apvts.getRawParameterValue(bassic::params::fxDriveAmount)->load()
            == Catch::Approx(0.15f));
    REQUIRE(processor.apvts.getRawParameterValue(bassic::params::fxChorusMix)->load()
            == Catch::Approx(0.0f));
}

TEST_CASE("PluginAudioProcessor processes blocks cleanly without NaN or Inf", "[dsp]")
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    PluginAudioProcessor processor;
    const double sampleRate = 48000.0;
    const int blockSize = 256;
    processor.prepareToPlay(sampleRate, blockSize);

    juce::AudioBuffer<float> buffer(2, blockSize);
    juce::MidiBuffer midi;

    buffer.clear();
    midi.addEvent(juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(100)), 0);
    processor.processBlock(buffer, midi);

    float maxAbs = 0.0f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        for (int i = 0; i < blockSize; ++i)
        {
            const float sample = buffer.getSample(ch, i);
            REQUIRE(std::isfinite(sample));
            maxAbs = std::max(maxAbs, std::abs(sample));
        }
    }
    REQUIRE(maxAbs > 0.0f);
}

TEST_CASE("PluginAudioProcessor persists and restores state across parameter types", "[state]")
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    PluginAudioProcessor processor;

    auto setParam = [&processor](const char* id, float realValue) {
        if (auto* param = processor.apvts.getParameter(id))
        {
            param->setValueNotifyingHost(param->convertTo0to1(realValue));
        }
    };

    setParam(bassic::params::sustain, 0.45f);
    setParam(bassic::params::filterCutoff, 640.0f);
    setParam(bassic::params::voiceMode, 1.0f);
    setParam(bassic::params::legato, 0.0f);
    setParam(bassic::params::osc2Octave, -1.0f);

    juce::MemoryBlock stateData;
    processor.getStateInformation(stateData);
    REQUIRE(stateData.getSize() > 0);

    PluginAudioProcessor restored;
    restored.setStateInformation(stateData.getData(), static_cast<int>(stateData.getSize()));

    REQUIRE(restored.apvts.getRawParameterValue(bassic::params::sustain)->load()
            == Catch::Approx(0.45f).margin(0.001f));
    REQUIRE(restored.apvts.getRawParameterValue(bassic::params::filterCutoff)->load()
            == Catch::Approx(640.0f).margin(0.5f));
    REQUIRE(restored.apvts.getRawParameterValue(bassic::params::voiceMode)->load()
            == Catch::Approx(1.0f).margin(0.001f));
    REQUIRE(restored.apvts.getRawParameterValue(bassic::params::legato)->load()
            == Catch::Approx(0.0f).margin(0.001f));
    REQUIRE(restored.apvts.getRawParameterValue(bassic::params::osc2Octave)->load()
            == Catch::Approx(-1.0f).margin(0.001f));
}
