#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "dsp/AnalogDrift.h"
#include "dsp/PolyBlepOscillator.h"

#include <array>
#include <cmath>
#include <vector>

TEST_CASE("PolyBlepOscillator generates bounded finite waveforms across bass frequencies", "[dsp]")
{
    constexpr double sampleRate = 48000.0;
    const std::array<bassic::params::Waveform, 4> waves {
        bassic::params::Waveform::saw,
        bassic::params::Waveform::pulse,
        bassic::params::Waveform::triangle,
        bassic::params::Waveform::sine
    };
    const std::array<double, 4> frequencies { 30.0, 55.0, 110.0, 440.0 };

    for (auto wave : waves)
    {
        for (double freq : frequencies)
        {
            bassic::dsp::PolyBlepOscillator osc;
            osc.prepare(sampleRate);
            osc.setWaveform(wave);
            osc.setFrequency(freq);
            osc.setPulseWidth(0.5);

            float maxAbs = 0.0f;
            for (int i = 0; i < 4800; ++i)
            {
                const float sample = osc.processSample();
                REQUIRE(std::isfinite(sample));
                REQUIRE(std::abs(sample) <= 1.2f);
                maxAbs = std::max(maxAbs, std::abs(sample));
            }
            REQUIRE(maxAbs > 0.5f);
        }
    }
}

TEST_CASE("PolyBlepOscillator sine wave matches expected frequency", "[dsp]")
{
    constexpr double sampleRate = 48000.0;
    constexpr double targetFreq = 110.0;

    bassic::dsp::PolyBlepOscillator osc;
    osc.prepare(sampleRate);
    osc.setWaveform(bassic::params::Waveform::sine);
    osc.setFrequency(targetFreq);

    int upwardZeroCrossings = 0;
    float prev = osc.processSample();
    for (int i = 1; i < static_cast<int>(sampleRate); ++i)
    {
        const float curr = osc.processSample();
        if (prev < 0.0f && curr >= 0.0f)
        {
            ++upwardZeroCrossings;
        }
        prev = curr;
    }

    REQUIRE(std::abs(upwardZeroCrossings - static_cast<int>(targetFreq)) <= 1);
}

TEST_CASE("PolyBlepOscillator pulse wave is DC-compensated across pulse widths", "[dsp]")
{
    constexpr double sampleRate = 48000.0;
    constexpr double freq = 100.0; // 480 samples/cycle -> 4800 samples = 10 exact cycles
    constexpr int numSamples = 4800;

    for (double pw : { 0.2, 0.8 })
    {
        bassic::dsp::PolyBlepOscillator osc;
        osc.prepare(sampleRate);
        osc.setWaveform(bassic::params::Waveform::pulse);
        osc.setFrequency(freq);
        osc.setPulseWidth(pw);

        double sum = 0.0;
        for (int i = 0; i < numSamples; ++i)
        {
            sum += static_cast<double>(osc.processSample());
        }

        const double mean = sum / static_cast<double>(numSamples);
        REQUIRE(std::abs(mean) < 0.02);
    }
}

TEST_CASE("PolyBlepOscillator supports deterministic retrigger and continuous free-run", "[dsp]")
{
    constexpr double sampleRate = 48000.0;

    bassic::dsp::PolyBlepOscillator oscA;
    oscA.prepare(sampleRate);
    oscA.setWaveform(bassic::params::Waveform::saw);
    oscA.setFrequency(110.0);

    std::vector<float> firstRun(64);
    for (int i = 0; i < 64; ++i)
    {
        firstRun[static_cast<std::size_t>(i)] = oscA.processSample();
    }

    const double freeRunPhase = oscA.getPhase();
    REQUIRE(freeRunPhase > 0.0);

    // Retrigger resets phase identically.
    oscA.reset(0.0);
    for (int i = 0; i < 64; ++i)
    {
        REQUIRE(oscA.processSample() == Catch::Approx(firstRun[static_cast<std::size_t>(i)]));
    }
}

TEST_CASE("AnalogDrift produces smooth bounded pitch offsets and zero when disabled", "[dsp]")
{
    constexpr double sampleRate = 48000.0;

    bassic::dsp::AnalogDrift drift;
    drift.prepare(sampleRate, 0xCAFEBABEu);

    for (int i = 0; i < 512; ++i)
    {
        REQUIRE(drift.processSample(0.0f) == 0.0f);
    }

    float maxAbsCents = 0.0f;
    float maxStepCents = 0.0f;
    float prev = drift.processSample(1.0f);

    for (int i = 1; i < static_cast<int>(sampleRate * 2.0); ++i)
    {
        const float current = drift.processSample(1.0f);
        REQUIRE(std::isfinite(current));
        REQUIRE(std::abs(current) <= bassic::dsp::AnalogDrift::maxDriftCents);

        maxAbsCents = std::max(maxAbsCents, std::abs(current));
        maxStepCents = std::max(maxStepCents, std::abs(current - prev));
        prev = current;
    }

    REQUIRE(maxAbsCents > 0.5f);
    REQUIRE(maxStepCents < 0.05f);

    bassic::dsp::AnalogDrift driftOtherSeed;
    driftOtherSeed.prepare(sampleRate, 0x13579BDFu);
    drift.reset();

    bool differs = false;
    for (int i = 0; i < 4096; ++i)
    {
        if (std::abs(drift.processSample(1.0f) - driftOtherSeed.processSample(1.0f)) > 1e-4f)
        {
            differs = true;
            break;
        }
    }
    REQUIRE(differs);
}
