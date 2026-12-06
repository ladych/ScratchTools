#pragma once

#include <cmath>
#include <cstddef>
#include <numbers>
#include <random>
#include <vector>

namespace stools::tuner::test
{

/// A band-limited tone: harmonics up to Nyquist with the given amplitudes (1st entry = fundamental), starting
/// at sample `start` of an endless signal so successive pieces join without a jump.
inline std::vector<float> harmonicTone(double frequencyHz,
                                       double sampleRate,
                                       std::size_t numSamples,
                                       const std::vector<double>& amplitudes,
                                       std::size_t start = 0)
{
    std::vector<float> samples(numSamples, 0.0F);
    for (std::size_t harmonic = 1; harmonic <= amplitudes.size(); ++harmonic)
    {
        const double harmonicHz = frequencyHz * static_cast<double>(harmonic);
        if (harmonicHz >= sampleRate / 2.0)
            break;
        const double step = 2.0 * std::numbers::pi * harmonicHz / sampleRate;
        for (std::size_t index = 0; index < numSamples; ++index)
            samples[index] += static_cast<float>(amplitudes[harmonic - 1] *
                                                 std::sin(step * static_cast<double>(start + index)));
    }
    return samples;
}

inline std::vector<float> sine(double frequencyHz,
                               double sampleRate,
                               std::size_t numSamples,
                               std::size_t start = 0,
                               double amplitude = 0.5)
{
    return harmonicTone(frequencyHz, sampleRate, numSamples, {amplitude}, start);
}

/// Sawtooth-like string tone: harmonic k with amplitude 0.5 / k, up to 40 harmonics.
inline std::vector<float>
stringTone(double frequencyHz, double sampleRate, std::size_t numSamples, std::size_t start = 0)
{
    std::vector<double> amplitudes;
    for (int harmonic = 1; harmonic <= 40; ++harmonic)
        amplitudes.push_back(0.5 / harmonic);
    return harmonicTone(frequencyHz, sampleRate, numSamples, amplitudes, start);
}

inline void addNoise(std::vector<float>& samples, double rmsAmplitude, unsigned seed = 1)
{
    std::mt19937 generator(seed);
    std::normal_distribution<double> distribution(0.0, rmsAmplitude);
    for (auto& sample : samples)
        sample += static_cast<float>(distribution(generator));
}

/// Exponential decay to `finalGain` over the whole signal, like a plucked string.
inline void applyDecay(std::vector<float>& samples, double finalGain)
{
    const double perSample = std::pow(finalGain, 1.0 / static_cast<double>(samples.size()));
    double gain = 1.0;
    for (auto& sample : samples)
    {
        sample = static_cast<float>(sample * gain);
        gain *= perSample;
    }
}

inline double withCents(double frequencyHz, double cents)
{
    return frequencyHz * std::exp2(cents / 1200.0);
}

} // namespace stools::tuner::test
