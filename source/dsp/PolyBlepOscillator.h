#pragma once

#include "Parameters.h"

#include <juce_core/juce_core.h>

#include <algorithm>
#include <cmath>

namespace bassic::dsp
{

/**
 * Band-limited PolyBLEP oscillator supporting Saw, DC-compensated Pulse (PWM),
 * Triangle, and Sine waveforms. Real-time safe with zero heap allocations.
 */
class PolyBlepOscillator
{
public:
    void prepare(double newSampleRate) noexcept
    {
        sampleRate = (newSampleRate >= 1.0) ? newSampleRate : 44100.0;
        reset(0.0);
    }

    void reset(double initialPhase = 0.0) noexcept
    {
        phase = wrapPhase(initialPhase);
    }

    void setWaveform(bassic::params::Waveform newWaveform) noexcept
    {
        waveform = newWaveform;
    }

    void setFrequency(double frequencyHz) noexcept
    {
        const double clampedHz = std::max(0.0, frequencyHz);
        phaseIncrement = std::clamp(clampedHz / sampleRate, 0.0, 0.49);
    }

    void setPulseWidth(double newPulseWidth) noexcept
    {
        pulseWidth = std::clamp(newPulseWidth, 0.05, 0.95);
    }

    [[nodiscard]] double getPhase() const noexcept
    {
        return phase;
    }

    float processSample() noexcept
    {
        double sample = 0.0;

        switch (waveform)
        {
            case bassic::params::Waveform::saw:
            {
                sample = (2.0 * phase - 1.0) - polyBlep(phase, phaseIncrement);
                break;
            }
            case bassic::params::Waveform::pulse:
            {
                const double naive = (phase < pulseWidth) ? 1.0 : -1.0;
                const double dcOffset = (2.0 * pulseWidth) - 1.0;
                const double shiftedPhase = wrapPhase(phase - pulseWidth);
                sample = naive + polyBlep(phase, phaseIncrement)
                       - polyBlep(shiftedPhase, phaseIncrement) - dcOffset;
                break;
            }
            case bassic::params::Waveform::triangle:
            {
                sample = 1.0 - 4.0 * std::abs(phase - 0.5);
                break;
            }
            case bassic::params::Waveform::sine:
            {
                sample = std::sin(juce::MathConstants<double>::twoPi * phase);
                break;
            }
        }

        phase += phaseIncrement;
        if (phase >= 1.0)
        {
            phase -= std::floor(phase);
        }

        return static_cast<float>(sample);
    }

    static double polyBlep(double t, double dt) noexcept
    {
        if (dt <= 0.0)
        {
            return 0.0;
        }

        if (t < dt)
        {
            const double x = t / dt;
            return x + x - x * x - 1.0;
        }

        if (t > 1.0 - dt)
        {
            const double x = (t - 1.0) / dt;
            return x * x + x + x + 1.0;
        }

        return 0.0;
    }

private:
    static double wrapPhase(double value) noexcept
    {
        double wrapped = value - std::floor(value);
        if (wrapped < 0.0)
        {
            wrapped += 1.0;
        }
        return wrapped;
    }

    double sampleRate = 44100.0;
    double phase = 0.0;
    double phaseIncrement = 0.0;
    double pulseWidth = 0.5;
    bassic::params::Waveform waveform = bassic::params::Waveform::saw;
};

} // namespace bassic::dsp
