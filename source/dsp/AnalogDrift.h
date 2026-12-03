#pragma once

#include <juce_core/juce_core.h>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace bassic::dsp
{

/**
 * Deterministic, smoothly lowpass-filtered analog pitch drift generator.
 * Produces pitch offsets in cents within [-maxDriftCents, +maxDriftCents].
 */
class AnalogDrift
{
public:
    static constexpr float maxDriftCents = 15.0f;

    void prepare(double newSampleRate, std::uint32_t seed = 0x12345678u) noexcept
    {
        sampleRate = (newSampleRate >= 1.0) ? newSampleRate : 44100.0;
        initialSeed = (seed != 0u) ? seed : 0x12345678u;

        // Smooth random target transitions with a ~0.6 Hz one-pole lowpass filter.
        const double cutoffHz = 0.6;
        smoothingCoeff = static_cast<float>(
            1.0 - std::exp(-juce::MathConstants<double>::twoPi * cutoffHz / sampleRate));
        updateIntervalSamples = std::max(1, static_cast<int>(sampleRate * 0.45));

        reset();
    }

    void reset() noexcept
    {
        prngState = initialSeed;
        samplesUntilNextTarget = 0;
        targetValue = 0.0f;
        currentValue = 0.0f;
    }

    float processSample(float driftAmount) noexcept
    {
        if (driftAmount <= 0.0f)
        {
            return 0.0f;
        }

        if (samplesUntilNextTarget <= 0)
        {
            targetValue = nextUniformBipolar();
            samplesUntilNextTarget = updateIntervalSamples;
        }
        --samplesUntilNextTarget;

        currentValue += smoothingCoeff * (targetValue - currentValue);
        const float clampedCurrent = std::clamp(currentValue, -1.0f, 1.0f);
        const float clampedAmount = std::clamp(driftAmount, 0.0f, 1.0f);
        return clampedCurrent * clampedAmount * maxDriftCents;
    }

    static float centsToRatio(float cents) noexcept
    {
        return std::exp2(cents / 1200.0f);
    }

private:
    float nextUniformBipolar() noexcept
    {
        // xorshift32
        std::uint32_t x = prngState;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        prngState = x;

        // Map upper 24 bits to [-1.0, 1.0]
        const float unit = static_cast<float>(x >> 8) * (1.0f / 16777215.0f);
        return (unit * 2.0f) - 1.0f;
    }

    double sampleRate = 44100.0;
    std::uint32_t initialSeed = 0x12345678u;
    std::uint32_t prngState = 0x12345678u;
    float smoothingCoeff = 0.0001f;
    int updateIntervalSamples = 19845;
    int samplesUntilNextTarget = 0;
    float targetValue = 0.0f;
    float currentValue = 0.0f;
};

} // namespace bassic::dsp
