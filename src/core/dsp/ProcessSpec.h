#pragma once

namespace stools::dsp
{

/// What a processor is prepared for before the audio thread calls it.
struct ProcessSpec
{
    double sampleRate = 0.0;
    /// The largest number of samples one process() call gets.
    int maxBlockSize = 0;
    int numChannels = 0;
};

} // namespace stools::dsp
